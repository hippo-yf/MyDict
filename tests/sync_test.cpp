#include "sync.h"
#include "core.h"
#include <QtTest>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QProcess>
#include <QDir>
#include <QFile>
#include <QCryptographicHash>
#include <QLockFile>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QUuid>
#include <QThread>
#include <QTimer>
#include <stdexcept>
#include <functional>
#include <thread>

using namespace MyDict;
namespace {
QString git(QString dir,QStringList args){
    QProcess p;p.setWorkingDirectory(dir);p.start("git",args);
    if(!p.waitForStarted(5000)||!p.waitForFinished(30000)||p.exitCode()!=0)
        throw std::runtime_error(("git fixture: "+QString::fromUtf8(p.readAllStandardError())).toUtf8().constData());
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}
QJsonObject config(QString repo){
    auto settings=defaultSettings();auto sync=settings.value("CacheSync").toObject();
    sync["Repository"]=repo;sync["PrivateKeyPath"]="";sync["KnownHostsPath"]="";
    settings["CacheSync"]=sync;return settings;
}
QJsonObject entry(QString word,QString summary="summary"){
    return {{"Word",word},{"Pair","en|zh-CN"},{"Translation",summary},{"Summary",summary},
        {"LookupSource","DeepSeek"},{"TranslationProvider","DeepSeek"},
        {"QueryEndpoint","https://api.deepseek.com/chat/completions"},{"LookupModel","test-model"},
        {"SuccessfulQueryAtUtc",QString("2026-11-03T00:00:00.000Z")}};
}
QString cacheRoot(QString dir,QString repository){
    Q_UNUSED(repository);
    return QDir(dir).filePath("cache-sync");
}
void write(QString path,QByteArray bytes){QFile f(path);if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size())throw std::runtime_error("fixture write");}
void editSql(QString path,std::function<void(QSqlDatabase &)> action){
    const auto name=QUuid::createUuid().toString();
    {auto db=QSqlDatabase::addDatabase("QSQLITE",name);db.setDatabaseName(path);if(!db.open())throw std::runtime_error("fixture sqlite");action(db);db.close();}
    QSqlDatabase::removeDatabase(name);
}
struct EnvironmentGuard {
    QByteArray name,old;bool existed;
    EnvironmentGuard(QByteArray key,QByteArray value):name(key),old(qgetenv(key.constData())),existed(qEnvironmentVariableIsSet(key.constData())){qputenv(name.constData(),value);}
    ~EnvironmentGuard(){if(existed)qputenv(name.constData(),old);else qunsetenv(name.constData());}
};
}
class SyncTests:public QObject{
    Q_OBJECT
private slots:
    void onlyCurrentSnapshotNamesAreRead(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git"),seed=temp.filePath("seed");
        git(temp.path(),{"init","--bare","--initial-branch=main",repo});git(temp.path(),{"clone",repo,seed});
        Database source(temp.filePath("source.sqlite"),"sync-test");source.initialize();source.store(entry("current-word"),false);
        source.backupShards(QDir(seed).filePath("sync-test"));
        Database ignored(QDir(seed).filePath("sync-test/unrecognized.sqlite"),"sync-test");ignored.initialize();ignored.store(entry("ignored-word"),false);
        ignored.backupTo(QDir(seed).filePath("archive/sync-test/words-000001.sqlite"));
        git(seed,{"config","user.name","Sync fixture"});git(seed,{"config","user.email","test@example.invalid"});
        git(seed,{"add","--","sync-test","archive"});git(seed,{"-c","commit.gpgsign=false","commit","-m","current format fixture"});git(seed,{"push","origin","HEAD:main"});
        const auto original=git(repo,{"rev-parse","main:sync-test/unrecognized.sqlite"});
        const auto local=temp.filePath("local");QDir().mkpath(local);Database db(QDir(local).filePath("words.sqlite"),"sync-test");db.initialize();
        CacheSync::run(local,config(repo),db.path(),"sync-test");
        QCOMPARE(db.page({},false,0).total,1);QVERIFY(!db.find("current-word","en|zh-CN").isEmpty());QVERIFY(db.find("ignored-word","en|zh-CN").isEmpty());
        QCOMPARE(git(repo,{"rev-parse","main:sync-test/unrecognized.sqlite"}),original);
    }
    void shardsKeepDefinitionsStableAcrossReviewAndAppend(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git");git(temp.path(),{"init","--bare","--initial-branch=main",repo});
        const auto local=temp.filePath("local");QDir().mkpath(local);Database db(QDir(local).filePath("words.sqlite"),"sync-test");db.initialize();
        for(int i=0;i<1001;++i)db.store(entry(QString("word-%1").arg(i,4,10,QLatin1Char('0'))),false);
        db.setFavorite("word-0000","en|zh-CN",true);
        db.saveDailyArticle({{"Date","2026-12-09"},{"Word","word-0000"},{"CreatedAt","2026-12-09T00:00:00.000Z"},{"Entry",entry("word-0000")}});
        auto settings=config(repo);CacheSync::run(local,settings,db.path(),"sync-test");
        const auto root=cacheRoot(local,repo),folder=QDir(root).filePath("sync-test");
        auto blob=[&](const QString &name){return git(repo,{"rev-parse","main:sync-test/"+name});};
        const auto first=blob("words-000001.sqlite"),last=blob("words-000002.sqlite"),state=blob("favorites.sqlite"),daily=blob("daily.sqlite"),weight=blob("weights.sqlite");
        for(int i=1;i<=2;++i)editSql(QDir(folder).filePath(QString("words-%1.sqlite").arg(i,6,10,QLatin1Char('0'))),[i](QSqlDatabase &sql){
            QSqlQuery q(sql);QVERIFY(q.exec("SELECT COUNT(*) FROM words"));QVERIFY(q.next());QCOMPARE(q.value(0).toInt(),i==1?1000:1);
            QVERIFY(q.exec("PRAGMA integrity_check"));QVERIFY(q.next());QCOMPARE(q.value(0).toString(),QString("ok"));
        });
        const auto head=git(repo,{"rev-parse","main"});CacheSync::run(local,settings,db.path(),"sync-test");QCOMPARE(git(repo,{"rev-parse","main"}),head);
        editSql(db.path(),[](QSqlDatabase &sql){QSqlQuery q(sql);QVERIFY(q.exec("INSERT OR REPLACE INTO review_state VALUES('word-0000','en|zh-CN',1.25,100,'review-token',2,3)"));});
        CacheSync::run(local,settings,db.path(),"sync-test");
        QCOMPARE(blob("words-000001.sqlite"),first);QCOMPARE(blob("words-000002.sqlite"),last);QCOMPARE(blob("favorites.sqlite"),state);QVERIFY(blob("weights.sqlite")!=weight);
        db.setFavorite("word-0001","en|zh-CN",true);CacheSync::run(local,settings,db.path(),"sync-test");
        QCOMPARE(blob("words-000001.sqlite"),first);QVERIFY(blob("favorites.sqlite")!=state);QCOMPARE(blob("daily.sqlite"),daily);
        const auto favoritesAfterChange=blob("favorites.sqlite"),weightsAfterChange=blob("weights.sqlite");
        db.saveDailyArticle({{"Date","2026-12-10"},{"Word","word-0001"},{"CreatedAt","2026-12-10T00:00:00.000Z"},{"Entry",entry("word-0001")}});
        CacheSync::run(local,settings,db.path(),"sync-test");
        QVERIFY(blob("daily.sqlite")!=daily);QCOMPARE(blob("favorites.sqlite"),favoritesAfterChange);QCOMPARE(blob("weights.sqlite"),weightsAfterChange);QCOMPARE(blob("words-000001.sqlite"),first);QCOMPARE(blob("words-000002.sqlite"),last);
        db.store(entry("aaa-new-word"),false);CacheSync::run(local,settings,db.path(),"sync-test");
        QCOMPARE(blob("words-000001.sqlite"),first);QVERIFY(blob("words-000002.sqlite")!=last);
        const auto lastAfterAppend=blob("words-000002.sqlite"),weightAfterReview=blob("weights.sqlite");
        auto updated=entry("word-0000","updated definition");updated["SuccessfulQueryAtUtc"]="2026-12-09T00:00:00.000Z";
        db.store(updated,false);CacheSync::run(local,settings,db.path(),"sync-test");
        QVERIFY(blob("words-000001.sqlite")!=first);QCOMPARE(blob("words-000002.sqlite"),lastAfterAppend);QCOMPARE(blob("weights.sqlite"),weightAfterReview);
        const auto fresh=temp.filePath("fresh");QDir().mkpath(fresh);Database restored(QDir(fresh).filePath("words.sqlite"),"sync-test");restored.initialize();
        CacheSync::run(fresh,config(repo),restored.path(),"sync-test",true);
        QCOMPARE(restored.page({},false,0).total,1002);QVERIFY(restored.isFavorite("word-0001","en|zh-CN"));
        QCOMPARE(restored.find("word-0000","en|zh-CN")["Summary"].toString(),QString("updated definition"));
        QCOMPARE(restored.dailyArticle("2026-12-09")["Word"].toString(),QString("word-0000"));
        editSql(restored.path(),[](QSqlDatabase &sql){QSqlQuery q(sql);QVERIFY(q.exec("SELECT log_weight,m,n FROM review_state WHERE normalized='word-0000'"));QVERIFY(q.next());QCOMPARE(q.value(0).toDouble(),1.25);QCOMPARE(q.value(1).toInt(),2);QCOMPARE(q.value(2).toInt(),3);
            QVERIFY(q.exec("SELECT r.log_weight FROM review_weights r JOIN words w ON w.id=r.word_id WHERE w.normalized='word-0000'"));QVERIFY(q.next());QCOMPARE(q.value(0).toDouble(),1.25);});
        const auto before=git(repo,{"rev-parse","main"});CacheSync::run(fresh,config(repo),restored.path(),"sync-test");QCOMPARE(git(repo,{"rev-parse","main"}),before);
    }
    void failuresAppendLogAndRetainPushDiagnostics(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git");git(temp.path(),{"init","--bare","--initial-branch=main",repo});
        const auto hook=QDir(repo).filePath("hooks/pre-receive");
        write(hook,"#!/bin/sh\necho 'test quota exceeded' >&2\nexit 1\n");
        QFile::setPermissions(hook,QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner);
        Database db(temp.filePath("words.sqlite"),"sync-test");db.initialize();db.store(entry("saved"),false);
        QVERIFY_EXCEPTION_THROWN(CacheSync::run(temp.path(),config(repo),db.path(),"sync-test"),std::runtime_error);
        QVERIFY_EXCEPTION_THROWN(CacheSync::run(temp.path(),config("invalid"),db.path(),"sync-test",true),std::runtime_error);
        QFile log(temp.filePath("cache-sync.log"));QVERIFY(log.open(QIODevice::ReadOnly));
        const auto lines=log.readAll().trimmed().split('\n');QCOMPARE(lines.size(),2);
        const auto first=QJsonDocument::fromJson(lines[0]).object(),second=QJsonDocument::fromJson(lines[1]).object();
        QCOMPARE(first["user"].toString(),QString("sync-test"));QCOMPARE(first["operation"].toString(),QString("sync"));
        QVERIFY(first["message"].toString().contains("test quota exceeded"));
        QVERIFY(first["message"].toString().contains("git push"));
        QVERIFY(QDateTime::fromString(first["time"].toString(),Qt::ISODateWithMs).isValid());
        QCOMPARE(second["operation"].toString(),QString("pull"));
        QVERIFY(!db.find("saved","en|zh-CN").isEmpty());
    }
    void alreadyCanceledDoesNotStartGitOrCreateFiles(){
        QTemporaryDir temp;const auto directory=temp.filePath("not-created");
        auto canceled=std::make_shared<std::atomic_bool>(true);QElapsedTimer elapsed;elapsed.start();
        QVERIFY_EXCEPTION_THROWN(CacheSync::run(directory,{},QDir(directory).filePath("words.sqlite"),"sync-test",false,canceled),std::runtime_error);
        QVERIFY(elapsed.elapsed()<1000);QVERIFY(!QFileInfo::exists(directory));
    }
    void cancellationKillsOnlyItsOwnWaitingGitProcess(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git");git(temp.path(),{"init","--bare","--initial-branch=main",repo});
        Database db(temp.filePath("words.sqlite"),"sync-test");db.initialize();
        const auto binaries=temp.filePath("fake-bin");QDir().mkpath(binaries);
#ifdef Q_OS_WIN
        const auto fake=QDir(binaries).filePath("git.exe");
#else
        const auto fake=QDir(binaries).filePath("git");
#endif
        QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(),fake));
        QFile::setPermissions(fake,QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner|QFile::ReadGroup|QFile::ExeGroup|QFile::ReadOther|QFile::ExeOther);
        EnvironmentGuard path("PATH",binaries.toUtf8()+QDir::listSeparator().toLatin1()+qgetenv("PATH"));
        EnvironmentGuard mode("MYDICT_TEST_FAKE_GIT_WAIT","1");
        auto canceled=std::make_shared<std::atomic_bool>(false);
        std::thread stop([canceled]{QThread::msleep(250);canceled->store(true);});
        QElapsedTimer elapsed;elapsed.start();QString message;
        try{CacheSync::run(temp.path(),config(repo),db.path(),"sync-test",false,canceled);}
        catch(const std::exception &e){message=QString::fromUtf8(e.what());}
        stop.join();QVERIFY2(message.contains(QString::fromUtf8("取消")),qPrintable(message));QVERIFY(elapsed.elapsed()<2000);
    }
    void twoDevicesConvergeAndPreserveUnfavoritedCache(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git");git(temp.path(),{"init","--bare","--initial-branch=main",repo});
        const auto aDir=temp.filePath("a"),bDir=temp.filePath("b");QDir().mkpath(aDir);QDir().mkpath(bDir);
        Database a(QDir(aDir).filePath("words.sqlite"),"sync-test"),b(QDir(bDir).filePath("words.sqlite"),"sync-test");a.initialize();b.initialize();
        a.store(entry("go"),true);a.setFavorite("go","en|zh-CN",true);
        const auto ac=config(repo),bc=config(repo);
        QVERIFY(!CacheSync::run(aDir,ac,a.path(),"sync-test").isEmpty());
        QCOMPARE(a.syncedRevision(),a.revision());
        CacheSync::run(bDir,bc,b.path(),"sync-test",true);QVERIFY(!b.find("go","en|zh-CN").isEmpty());QVERIFY(b.isFavorite("go","en|zh-CN"));
        b.setFavorite("go","en|zh-CN",false);const auto rows=b.page({},false,0);QCOMPARE(rows.total,1);
        CacheSync::run(bDir,bc,b.path(),"sync-test");CacheSync::run(aDir,ac,a.path(),"sync-test",true);
        QVERIFY(!a.find("go","en|zh-CN").isEmpty());QVERIFY(!a.isFavorite("go","en|zh-CN"));
        CacheSync::run(aDir,ac,a.path(),"sync-test");CacheSync::run(bDir,bc,b.path(),"sync-test",true);
        QVERIFY(!b.find("go","en|zh-CN").isEmpty());
        const auto tree=git(repo,{"ls-tree","-r","--name-only","main"});
        QVERIFY(tree.contains("sync-test/words-000001.sqlite"));QCOMPARE(tree.split('\n').size(),4);QVERIFY(!tree.contains(".json"));
    }
    void dirtyTrackedFileSurvivesRemotePull(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git");git(temp.path(),{"init","--bare","--initial-branch=main",repo});
        const auto aDir=temp.filePath("a"),bDir=temp.filePath("b");QDir().mkpath(aDir);QDir().mkpath(bDir);
        Database a(QDir(aDir).filePath("words.sqlite"),"sync-test"),b(QDir(bDir).filePath("words.sqlite"),"sync-test");a.initialize();b.initialize();
        const auto ac=config(repo),bc=config(repo);a.store(entry("one"),false);CacheSync::run(aDir,ac,a.path(),"sync-test");
        const auto root=cacheRoot(aDir,repo);
        // Keep the fixture deterministic across Git for Windows configurations;
        // otherwise autostash may legitimately check this text out as CRLF.
        git(root,{"config","core.autocrlf","false"});
        write(QDir(root).filePath("notes.txt"),"committed\n");
        git(root,{"add","notes.txt"});git(root,{"-c","commit.gpgsign=false","commit","-m","fixture notes"});git(root,{"push","origin","HEAD:main"});
        CacheSync::run(bDir,bc,b.path(),"sync-test",true);b.store(entry("two"),false);CacheSync::run(bDir,bc,b.path(),"sync-test");
        write(QDir(root).filePath("notes.txt"),"local unstaged edit\n");
        CacheSync::run(aDir,ac,a.path(),"sync-test",true);
        QFile f(QDir(root).filePath("notes.txt"));QVERIFY(f.open(QIODevice::ReadOnly));QCOMPARE(f.readAll(),QByteArray("local unstaged edit\n"));
        QVERIFY(!a.find("two","en|zh-CN").isEmpty());
    }
    void shardsImportLowerRevisionAndIsolateUsers(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git"),seed=temp.filePath("seed");
        git(temp.path(),{"init","--bare","--initial-branch=main",repo});git(temp.path(),{"clone",repo,seed});
        Database source(temp.filePath("source.sqlite"),"sync-test");source.initialize();source.store(entry("seed-word"),false);
        source.backupShards(QDir(seed).filePath("sync-test"));
        Database other(temp.filePath("other.sqlite"),"other");other.initialize();other.store(entry("private"),false);other.backupShards(QDir(seed).filePath("other"));
        git(seed,{"config","user.name","Sync fixture"});git(seed,{"config","user.email","test@example.invalid"});
        git(seed,{"add","--","sync-test","other"});git(seed,{"-c","commit.gpgsign=false","commit","-m","seed shards"});git(seed,{"push","origin","HEAD:main"});
        const auto otherBlob=git(repo,{"rev-parse","main:other/words-000001.sqlite"});
        const auto local=temp.filePath("local");QDir().mkpath(local);
        Database db(QDir(local).filePath("words.sqlite"),"sync-test");db.initialize();
        auto settings=config(repo);CacheSync::run(local,settings,db.path(),"sync-test");
        QCOMPARE(git(cacheRoot(local,repo),{"rev-parse","--is-shallow-repository"}),QString("true"));
        QVERIFY(!db.find("seed-word","en|zh-CN").isEmpty());QVERIFY(db.find("private","en|zh-CN").isEmpty());
        QCOMPARE(git(repo,{"rev-parse","main:other/words-000001.sqlite"}),otherBlob);
        git(seed,{"pull","--ff-only"});
        Database remote(QDir(seed).filePath("sync-test/words-000001.sqlite"),"sync-test");remote.initialize();
        remote.store(entry("from-another-device"),false);
        editSql(remote.path(),[](QSqlDatabase &db){QSqlQuery q(db);QVERIFY(q.exec("UPDATE metadata SET value='0' WHERE key='revision'"));QVERIFY(q.exec("PRAGMA wal_checkpoint(TRUNCATE)"));});
        git(seed,{"add","sync-test/words-000001.sqlite"});git(seed,{"-c","commit.gpgsign=false","commit","-m","other device lower revision"});git(seed,{"push","origin","HEAD:main"});
        CacheSync::run(local,settings,db.path(),"sync-test",true);
        QVERIFY(!db.find("from-another-device","en|zh-CN").isEmpty());
        settings=config(repo);CacheSync::run(local,settings,db.path(),"sync-test");
        QCOMPARE(git(repo,{"ls-tree","-r","--name-only","main"}).split('\n').size(),8);
    }
    void syncLockAndInvalidRepositoryKeepLocalData(){
        QTemporaryDir temp;const auto repo=temp.filePath("remote.git");git(temp.path(),{"init","--bare","--initial-branch=main",repo});
        Database db(temp.filePath("words.sqlite"),"sync-test");db.initialize();db.store(entry("go"),false);
        const auto root=cacheRoot(temp.path(),repo);QDir().mkpath(root);QLockFile lock(QDir(root).filePath("sync.lock"));QVERIFY(lock.tryLock());
        QVERIFY_EXCEPTION_THROWN(CacheSync::run(temp.path(),config(repo),db.path(),"sync-test"),std::runtime_error);
        QVERIFY_EXCEPTION_THROWN(CacheSync::run(temp.path(),config("https://example.invalid/repo"),db.path(),"sync-test"),std::runtime_error);
        QVERIFY(!db.find("go","en|zh-CN").isEmpty());
    }


};
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    // A private copy of this test executable acts as a sleeping Git subprocess;
    // no network, shell helper or unrelated process is involved in cancellation.
    if(qgetenv("MYDICT_TEST_FAKE_GIT_WAIT")=="1"&&QFileInfo(app.applicationFilePath()).completeBaseName()=="git"){
        QTimer::singleShot(30000,&app,&QCoreApplication::quit);return app.exec();
    }
    SyncTests tests;return QTest::qExec(&tests,argc,argv);
}
#include "sync_test.moc"
