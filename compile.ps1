param (
    [string]$mode = "full",
    [string]$endPath = ""
)
# full, run, build, buildP
$RootDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$CodeDir = Join-Path $RootDir "code"
$BuildDir = Join-Path $RootDir "build"

$OutPath = "$BuildDir/glyph.exe"

$EnumToStrSrc = Join-Path "$CodeDir" "tools/enumtostr.c"
$EnumToStrBin = Join-Path "$BuildDir" "enumtostr.exe"

New-Item -Type Directory -Force -Path "$BuildDir" | Out-Null

$Sources = @(
    "main.c"

    "input/config_parser.c"
    "input/input_parser.c"
    "input/input.c"

    "system/io.c"

    "res/res.c"

    "string/buffer_a.c"
    "string/buffer_u32.c"
    "string/buffer_shared.c"
    "string/list.c"
    "string/syntax.c"
)

$TempSrc = "$BuildDir/temp.c"

$IncludeDirs = @(
    "."
)

$LibFlags = @(
    #"-Wl,-rdynamic"
    # "-lOneCore"
    # "-luuid"
    #"-lShell32"
)

$Flags = @(
    "-masm=intel"
    "-DWINDOWS"
    "-std=c23"
    
    "-Wall"
    "-Wextra"
    "-pedantic"
    "-Wno-duplicate-decl-specifier"
    # "-Wno-enum-conversion"
    "-Wno-unused-parameter"

    "-fdiagnostics-color=always"
)
$FlagsDebug = @(
    "-g3"
    "-O0"
    "-DDEBUG"
)
$FlagsProd = @(
    "-O2"
)

$Sources = $Sources | ForEach-Object { Join-Path "$CodeDir" "$_" }
$OtherSources = $OtherSources | ForEach-Object { Join-Path "$RootDir" "$_" }
$IncludeDirs = $IncludeDirs | ForEach-Object { "-I$CodeDir/" + "$_" }

$ResourceDir = Join-Path $RootDir "resources"
$ResourceObj = Join-Path $RootDir "build/icon.obj"

# echo $Sources
# echo $IncludeDirs $IncludeDirs

if($mode -eq "buildTools" -OR $mode -eq "full"){
    gcc $EnumToStrSrc $IncludeDirs $Flags $FlagsProd -o $EnumToStrBin
}

if($mode -eq "build" -OR $mode -eq "buildP" -OR $mode -eq "full"){
    Remove-Item "$TempSrc" -Force -ErrorAction SilentlyContinue | Out-Null

    & $EnumToStrBin "$CodeDir/res/command_types.h" "$TempSrc" "command_type"
    & $EnumToStrBin "$CodeDir/input/parser.h" "$TempSrc" "special_key_code"

    windres "$ResourceDir/icon.rc" "-I$ResourceDir" -O coff -o "$ResourceObj"
}

if($mode -eq "build"){
    gcc $Sources "$TempSrc" "$ResourceObj" $IncludeDirs $Flags $FlagsDebug $LibFlags "-o" "$OutPath"
    #echo gcc $Sources "$TempSrc" "$ResourceObj" $IncludeDirs $Flags $FlagsDebug $LibFlags "-o" "$OutPath"
}
if($mode -eq "buildP" -OR $mode -eq "full"){
    gcc $Sources "$TempSrc" "$ResourceObj" $IncludeDirs $Flags $FlagsProd $LibFlags "-o" "$OutPath"
}
if($mode -eq "run"){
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