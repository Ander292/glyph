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

IncludeDirs=(
    "."
)

Flags=(
    "-masm=intel"
    "-g"
    "-DDEBUG"
    "-DUNIX"
    "-std=c2x"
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

if [ $mode == "build" -o $mode == "full" ]
then
    $gccPath ${Sources[@]} ${IncludeDirs[@]} ${Flags[@]} -o $OutputExe
fi

if [ $mode == "run"  -o  $mode == "full" ]
then
    $OutputExe
fi