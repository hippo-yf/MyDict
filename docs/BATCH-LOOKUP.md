# 批量查询词汇

每行一个词或完整短语，例如 `take care of`、`all saints’ day`、`rock & roll`。连续空格会合并，弯撇号会转换成英文直撇号。

正式查询时，日志旁会生成同名的 `.failed.txt` 文件。最终查询失败或保存失败的词条逐行写入，跳过的词条和未开始的任务不计入。可用 `-FailedPath` 指定新文件，已有失败清单不会被覆盖。预览模式不创建失败清单。

仅重试失败项时，把上次的失败清单作为 `-WordList` 输入即可。任务若提前停止，请重新运行原词表以补齐未开始的词条。

在项目目录打开 PowerShell，运行：

```powershell
.\tools\Batch-Lookup.cmd -WordList .\vocabulary-downloads\CET6\words.txt -Provider TeleAI -Concurrency 6
```

脚本调用 `bin/MyDictTool.exe`，读取 `bin/settings.json` 的对应接口密钥以及当前用户词库。运行前关闭 MyDict，同一词库不能同时运行多个导入任务。

- 输入文件使用 UTF-8，每行一个英语单词或短语，也支持现有编号词表。
- 默认使用 TeleAI、6 路并发，启动请求的间隔为 500 毫秒；不会修改应用默认接口。
- 跳过词库中任何来源的已有词汇，不改变已有词汇的收藏状态。
- 新词默认只写入缓存，添加 `-Favorite` 可收藏新查询的词汇。
- 所有大模型结果统一记为 DeepSeek 来源，保留实际模型与接口信息。
- 终端显示逐词进度和进度条，词表旁生成带时间戳的 UTF-8 日志。
- 每个完成的词立即保存；中断后用相同命令重跑即可跳过已保存词汇。不要在导入中启动应用或同步。

可选参数：`-Provider DeepSeek`、`-Concurrency 8`、`-DelayMs 1000`、`-Retries 2`、`-Limit 10`、`-DataDir D:\其他运行目录`、`-LogPath D:\日志\import.log`。

仅检查输入，不查询或写入词库：

```powershell
.\tools\Batch-Lookup.cmd -WordList .\vocabulary-downloads\CET6\words.txt -DryRun
```

退出码：0 表示全部处理成功（含跳过）；1 表示停止或配置错误；2 表示部分查询失败。失败词可从日志查看并重试。
