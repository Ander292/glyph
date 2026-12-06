mode="full"
gccPath="cc"

if [ $# -ne 1 ]; then
    echo "Usage: `basename $0` <mode>"
    exit 1
else
    mode=$1
fi

Program="glyph"
RootDir="`pwd`"

CodeDir="$RootDir/code"

BuildDir="$RootDir/build"
ProgramDir="$RootDir"

OutputExe="$BuildDir/$Program"

EnumToStrSrc="$CodeDir/tools/enumtostr.c"
EnumToStrBin="$BuildDir/enumtostr"

mkdir "$BuildDir" 2> /dev/null
mkdir "$BinDir" 2> /dev/null
mkdir "$ObjDir" 2> /dev/null
mkdir "$EmulatorDir" 2> /dev/null
mkdir "$AssetsDir" 2> /dev/null
mkdir "$SharedDir" 2> /dev/null

Sources=(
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

TempSrc="$BuildDir/temp.c"

IncludeDirs=(
    "."
)

Flags=(
    "-masm=intel"
    "-DUNIX"
    "-std=c2x"

    "-Wall"
    "-Wextra"
    "-pedantic"
    "-Wno-duplicate-decl-specifier"
    "-Wno-enum-conversion"
    "-Wno-unused-parameter"

    "-fdiagnostics-color=always"
)

FlagsDebug=(
    "-g"
    "-DDEBUG"
)

FlagsProd=(
    "-O2"
)

i=0
for src in ${Sources[@]}; do
    Sources[i]="$CodeDir/$src"
    i=`expr $i + 1`
done

i=0
for src in ${IncludeDirs[@]}; do
    IncludeDirs[i]="-I$CodeDir/$src"
    i=`expr $i + 1`
done

if [ $mode == "build" -o $mode == "buildP" -o $mode == "full" ]
then
    rm "$TempSrc" -f 2> /dev/null

    $EnumToStrBin "$CodeDir/res/command_types.h" "$TempSrc" "command_key"
    $EnumToStrBin "$CodeDir/res/command_types.h" "$TempSrc" "command_type"
fi

if [ $mode == "build" -o $mode == "full" ]
then
    $gccPath "$EnumToStrSrc" ${Sources[@]} ${IncludeDirs[@]} ${Flags[@]} ${FlagsProd[@]} -o $OutputExe
fi

if [ $mode == "buildP" ]
then
    $gccPath "$TempSrc" ${Sources[@]} ${IncludeDirs[@]} ${Flags[@]} ${FlagsDebug[@]} -o $OutputExe
fi

if [ $mode == "run"  -o  $mode == "full" ]
then
    $OutputExe
fi

if [ $mode == "buildTools" ]
then
    $gccPath "$EnumToStrSrc" ${IncludeFlags[@]} ${Flags[@]} ${FlagsProd[@]} -o "$EnumToStrBin"
fi