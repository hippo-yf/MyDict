#include "sync.h"
#include "core.h"
#include <QDir>
#include <QElapsedTimer>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLockFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QMutex>
#include <QMutexLocker>
#include <stdexcept>

namespace MyDict {
namespace {
[[noreturn]] void error(const QString &message) { throw std::runtime_error(message.toUtf8().constData()); }
void logFailure(const QString &directory,const QString &username,bool pullOnly,const QString &message) {
    static QMutex mutex;QMutexLocker guard(&mutex);
    QDir().mkpath(directory);
    QFile log(QDir(directory).filePath("cache-sync.log"));
    const QJsonObject record{{"time",QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
        {"level","error"},{"user",username},{"operation",pullOnly?"pull":"sync"},{"message",message}};
    const auto line=QJsonDocument(record).toJson(QJsonDocument::Compact)+'\n';
    if(!log.open(QIODevice::WriteOnly|QIODevice::Append)||log.write(line)!=line.size()||!log.flush())
        qWarning("Unable to append cache-sync.log");
}
// GIT_SSH_COMMAND is parsed by Git's POSIX shell, including Git for Windows.
// Double quotes inside single quotes are already literal; adding backslashes
// would change the value passed to OpenSSH's -o option parser.
QString quote(const QString &s) { QString x=s; x.replace('\'', QStringLiteral("'\\''")); return "'"+x+"'"; }
class Git {
public:
    QString directory; QProcessEnvironment environment;
    std::shared_ptr<std::atomic_bool> canceled;
    mutable QString lastError;
    void checkCanceled() const {
        if(canceled && canceled->load()) error(QStringLiteral("已取消 Gitee 同步，本地 SQLite 已保留。"));
    }
    QString call(const QStringList &args, bool allowFailure=false) const {
        checkCanceled();
        QProcess p; p.setWorkingDirectory(directory); p.setProcessEnvironment(environment);
        p.start("git", args);
        const int timeoutMs=(args.value(0)=="fetch"||args.value(0)=="push"||args.value(0)=="ls-remote")?300000:45000;
        QElapsedTimer elapsed;elapsed.start();
        while(p.state()==QProcess::Starting && !p.waitForStarted(100)) {
            if(canceled && canceled->load()) {p.kill();p.waitForFinished(500);checkCanceled();}
            if(elapsed.elapsed()>=5000) {p.kill();p.waitForFinished(500);error(QStringLiteral("无法启动 Git，请安装 Git 并加入 PATH。"));}
        }
        if(p.error()==QProcess::FailedToStart) error(QStringLiteral("无法启动 Git，请安装 Git 并加入 PATH。"));
        while(p.state()!=QProcess::NotRunning && !p.waitForFinished(100)) {
            if(canceled && canceled->load()) {p.kill();p.waitForFinished(500);checkCanceled();}
            if(elapsed.elapsed()>=timeoutMs) {
                p.kill();p.waitForFinished(500);
                const auto detail=QString::fromUtf8(p.readAllStandardError()).trimmed().right(4096);
                error(QStringLiteral("Gitee 同步超时：git %1，已等待 %2 秒；本地 SQLite 已保留。%3")
                    .arg(args.value(0)).arg(timeoutMs/1000).arg(detail.isEmpty()?QString():"\n"+detail));
            }
        }
        checkCanceled();
        const auto output=QString::fromUtf8(p.readAllStandardOutput()).trimmed();
        const auto message=QString::fromUtf8(p.readAllStandardError()).trimmed();
        if (p.exitStatus()!=QProcess::NormalExit || p.exitCode()!=0) {
            lastError="git "+args.value(0)+": "+(message.isEmpty()?output:message);
            if (allowFailure) return QString();
            error(QStringLiteral("Gitee 同步失败：")+lastError);
        }
        // A non-null empty string distinguishes success from failure.
        return output.isNull() ? QStringLiteral("") : output;
    }
    void rebase() const {
        call({"rebase","--autostash","origin/main"});
        if (!call({"diff","--name-only","--diff-filter=U"}).isEmpty())
            error(QStringLiteral("同步目录存在合并冲突，请处理后重试；本地数据已保留。"));
    }
};
}
QString CacheSync::run(QString directory,QJsonObject settings,QString dbPath,QString username,bool pullOnly,
                       std::shared_ptr<std::atomic_bool> canceled) {
    try {
    if(canceled && canceled->load()) error(QStringLiteral("已取消 Gitee 同步，本地 SQLite 已保留。"));
    const auto options=settings.value("CacheSync").toObject();
    const auto repository=options.value("Repository").toString();
    const bool local=QFileInfo(repository).isAbsolute() && QFileInfo(QDir(repository).filePath("HEAD")).isFile()
                     && QDir(QDir(repository).filePath("objects")).exists();
    if (!local && !QRegularExpression("^git@gitee\\.com:[A-Za-z0-9_-]+/[A-Za-z0-9_.-]+\\.git$").match(repository).hasMatch())
        error(QStringLiteral("CacheSync.Repository 需为 Gitee SSH 仓库或本地 bare Git 仓库。"));
    if (!QRegularExpression("^[a-z0-9_-]{1,64}$").match(username).hasMatch()) error(QStringLiteral("username 无效。"));
    const auto root=QDir(directory).filePath("cache-sync");
    if (!QDir().mkpath(root)) error(QStringLiteral("无法创建同步目录。"));
    QLockFile lock(QDir(root).filePath("sync.lock")); lock.setStaleLockTime(0);
    if (!lock.tryLock(0)) error(QStringLiteral("另一项同步正在进行，请稍后重试。"));
    auto env=QProcessEnvironment::systemEnvironment(); env.insert("GIT_TERMINAL_PROMPT","0");
    QString ssh="ssh -o BatchMode=yes -o ConnectTimeout=15 -o StrictHostKeyChecking=yes";
    for (const auto &key: {QStringLiteral("PrivateKeyPath"),QStringLiteral("KnownHostsPath")}) {
        QString path=options.value(key).toString();
        if(path.isEmpty()) continue;
        if(path.contains('\n') || path.contains('\r') || path.contains('"')) error(QStringLiteral("SSH 文件路径包含无效字符。"));
        if (QDir::isRelativePath(path)) path=QDir(directory).absoluteFilePath(path);
        if (!QFileInfo(path).isFile()) error(QStringLiteral("SSH 配置的文件不存在：")+key);
        path=QDir::fromNativeSeparators(path);
        if(key=="PrivateKeyPath") ssh+=" -o IdentitiesOnly=yes -i "+quote(path);
        else ssh+=" -o "+quote("UserKnownHostsFile=\""+path+"\"");
    }
    env.insert("GIT_SSH_COMMAND",ssh);
    Git git{root,env,canceled};
    if (!QDir(QDir(root).filePath(".git")).exists()) {
        git.call({"init","--initial-branch=main"}); git.call({"remote","add","origin",repository});
    }
    if (git.call({"config","--get","remote.origin.url"})!=repository) error(QStringLiteral("同步仓库地址不匹配。"));
    git.call({"config","user.name","MyDict Qt"}); git.call({"config","user.email","mydict@users.noreply.gitee.com"});
    Database db(dbPath,username); db.initialize();
    const auto userFolder=QDir(root).filePath(username);
    auto pull=[&]() {
        // A first checkout needs only the current snapshot, not the repository's
        // potentially gigabytes of historical SQLite blobs. Later incremental
        // fetches retain ancestry for the existing rebase workflow.
        const bool firstFetch=git.call({"rev-parse","--verify","HEAD"},true).isNull();
        QStringList fetch{"fetch","--no-tags"};
        if(firstFetch)fetch.append("--depth=1");
        fetch.append("origin");
        // Git's depth-limited fetch returns failure for an empty remote.
        if(!firstFetch||!git.call({"ls-remote","--heads","origin"}).isEmpty())git.call(fetch);
        if (!git.call({"rev-parse","--verify","refs/remotes/origin/main"},true).isNull()) {
            if (!git.call({"rev-parse","--verify","HEAD"},true).isNull()) git.rebase();
            else git.call({"checkout","-B","main","origin/main"});
        }
        auto names=QDir(userFolder).entryList({"words-*.sqlite"},QDir::Files,QDir::Name);
        const QRegularExpression wordShard("^words-[0-9]{6,}\\.sqlite$");
        for(const auto &name:names)if(!wordShard.match(name).hasMatch())
            error(QStringLiteral("Invalid word shard name."));
        for(const auto &name:{QStringLiteral("weights.sqlite"),QStringLiteral("favorites.sqlite"),QStringLiteral("daily.sqlite")})
            if(QFileInfo::exists(QDir(userFolder).filePath(name)))names.append(name);
        for(const auto &name:names) {
            git.checkCanceled();db.mergeFrom(QDir(userFolder).filePath(name));
        }
    };
    pull();
    if(pullOnly) return QStringLiteral("已拉取共享词库，本地 SQLite 已保存。");
    for(int attempt=0;attempt<3;++attempt) {
        // Publish only current-format snapshots for this user in one commit.
        git.checkCanceled();const qint64 revision=db.revision();
        QStringList snapshots;
        for(const auto &name:db.backupShards(userFolder))snapshots.append(username+"/"+name);
        QStringList paths=snapshots;
        QStringList add{"add","--"};add.append(snapshots);git.call(add);
        QStringList diff{"diff","--cached","--name-only","--"};diff.append(paths);
        if (!git.call(diff).isEmpty()) {
            QStringList commit{"-c","commit.gpgsign=false","commit","-m","Sync Qt SQLite cache for "+username,"--only","--"};commit.append(paths);
            git.call(commit);
        }
        if (!git.call({"push","origin","HEAD:main"},true).isNull()) { db.markSynced(revision); return QStringLiteral("同步完成，共享词库已保存到 Gitee。"); }
        if(attempt<2)pull();
    }
    error(QStringLiteral("Gitee 推送失败，本地数据及提交均已保留，可点击重试。\n")+git.lastError);
    } catch(const std::exception &e) {
        // Closing the app cancels sync intentionally; it is not an update failure.
        if(!canceled||!canceled->load())logFailure(directory,username,pullOnly,QString::fromUtf8(e.what()));
        throw;
    }
}
}
