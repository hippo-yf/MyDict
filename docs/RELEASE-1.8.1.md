# MyDict Qt 1.8.1

- Fixed Microsoft YaHei bold font selection on Windows with the FreeType renderer.
- Wordbook words now default to Regular weight. Configure `Styles` → `02_单词本` → `number.book.word_weight`: 400 Regular, 600 DemiBold, 700 Bold. Changes reload automatically.
- Updated the default interface font to Calibri; Chinese body text continues to use Microsoft YaHei.
- Added regression checks for the actual bold font face and font weight.

Windows x64, Linux x64, macOS arm64 and x64 packages include runtime dependencies and SHA256 checksums.
