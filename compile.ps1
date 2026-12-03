param (
    [string]$mode = "full",
    [string]$endPath = ""
)
# full, run, build, buildP
$RootDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$CodeDir = Join-Path $RootDir "code"
$Program = "build/glyph.exe"

$OutPath = Join-Path "$RootDir" "$Program"

$Sources = @(
    "main.c"

    "input_parser.c"
    "system/io.c"

    "res/res.c"

    "string/buffer_a.c"
    "string/buffer_u32.c"
    "string/buffer_shared.c"
    "string/list.c"
    "string/syntax.c"
)

$IncludeDirs = @(
    "."
)

$Flags = @(
    "-masm=intel"
    "-DWINDOWS"
    "-std=c23"
    
    "-Wall"
    "-Wextra"
    "-pedantic"
    "-Wno-duplicate-decl-specifier"
    "-Wno-enum-conversion"
    "-Wno-unused-parameter"
)
$FlagsDebug = @(
    "-g"
    "-DDEBUG"
)
$FlagsProd = @(
    "-O2"
)

$Sources = $Sources | ForEach-Object { Join-Path "$CodeDir" "$_" }
$IncludeFlags = $IncludeFlags | ForEach-Object { "-I$CodeDir" + "$_" }

# echo $Sources
# echo $IncludeFlags

if($mode -eq "build" -OR $mode -eq "full"){
    gcc $Sources $IncludeFlags $Flags $FlagsDebug -o $OutPath
}
if($mode -eq "buildP"){
    gcc $Sources $IncludeFlags $Flags $FlagsProd -o $OutPath
}
if($mode -eq "run" -OR $mode -eq "full"){
    if($endPath -eq ""){
        & $OutPath
    }else{
        & $OutPath $endPath
    }
}
if($mode -eq "update"){
    if($endPath -eq ""){
        cp "$OutPath" "C:\\bin\"
    }else{
        cp "$OutPath" "$endPath"
    }
}