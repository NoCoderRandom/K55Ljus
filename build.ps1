$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force -Path build | Out-Null
    $flags = @('-std=c17','-Os','-Wall','-Wextra','-Werror','-DUNICODE','-D_UNICODE',
               '-D_WIN32_WINNT=0x0A00','-static','-s','-finput-charset=UTF-8',
               '-Wl,--nxcompat,--dynamicbase,--high-entropy-va,--no-insert-timestamp')
    & gcc @flags test.c -o build/test.exe -lhid -lcfgmgr32
    if ($LASTEXITCODE) { throw 'Test build failed.' }
    & .\build\test.exe
    if ($LASTEXITCODE) { throw 'Offline tests failed.' }
    & gcc @flags test_languages.c i18n.c -o build/test_languages.exe -ladvapi32 -lgdi32
    if ($LASTEXITCODE) { throw 'Language test build failed.' }
    & .\build\test_languages.exe
    if ($LASTEXITCODE) { throw 'Language tests failed.' }
    & windres --codepage=65001 app.rc -O coff -o build/app.res
    if ($LASTEXITCODE) { throw 'App resources failed.' }
    & gcc @flags -municode -mwindows main.c panel.c picker.c i18n.c k55.c build/app.res -o build/K55Ljus.exe -lhid -lcfgmgr32 -lcomctl32 -lgdi32 -lshell32 -ldwmapi -ladvapi32
    if ($LASTEXITCODE) { throw 'App build failed. Close the build copy first.' }
    & windres --codepage=65001 setup.rc -O coff -o build/setup.res
    if ($LASTEXITCODE) { throw 'Installer resources failed.' }
    & gcc @flags -municode -mwindows setup.c i18n.c build/setup.res -o build/K55Setup.exe -lole32 -luuid -lshell32 -ladvapi32 -lversion
    if ($LASTEXITCODE) { throw 'Installer build failed.' }
    if (Test-Path -LiteralPath 'LAS-MIG.txt') {
        Compress-Archive -Path 'build/K55Ljus.exe','build/K55Setup.exe','LAS-MIG.txt','QUICKSTART.txt' -DestinationPath 'build/K55Ljus-1.1.0-win64.zip' -Force
    }
    Get-ChildItem build/K55* | Select-Object Name,Length
} finally {
    Pop-Location
}
