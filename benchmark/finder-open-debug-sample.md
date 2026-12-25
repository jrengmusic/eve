## run

| key      | type   | value                                                |
|----------|--------|------------------------------------------------------|
| epochs   | int    | 1                                                    |
| command  | string | ../Builds/ProfileDebug/EVE.app/Contents/MacOS/EVE    |
| samples  | string | finder-open-debug-sample-samples.md                  |
| output   | string | finder-open-debug-sample-report.md                   |
| baseline | string |                                                      |

## sample

| key        | type | value |
|------------|------|-------|
| intervalMs | int  | 1     |
| stackDepth | int  | 64    |

## profiler

| key   | type   | value                                                                                                                                                                                                                     |
|-------|--------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| shell | string | /bin/zsh                                                                                                                                                                                                                  |
| args  | string | -c "open /Users/jreng/Documents/Poems/dev/eve/Builds/ProfileDebug/EVE.app; sleep 2; for i in 1 2 3; do printf '\033]1337;EVE;finder;dir=/Users/jreng\007'; sleep 12; done" |

## toolchain

| command | flag                                                                                                                                                                       |
|---------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| cmake   | -S .. -B ../Builds/ProfileDebug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCAST_SIGN=OFF -DCAST_PROFILE=ON -DCMAKE_OSX_ARCHITECTURES= -DCAST_PLUGIN_FORMAT=                        |
| ninja   | -C ../Builds/ProfileDebug EVE_Standalone                                                                                                                                   |
