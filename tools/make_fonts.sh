set -e
cd "$(dirname "$0")/.."
mkdir -p romfs/fonts
mkbcfnt -s 48   -w tools/fonts/charset_title.txt -o romfs/fonts/roboto64.bcfnt tools/fonts/Roboto-Regular.ttf
mkbcfnt -s 22.5 -w tools/fonts/charset.txt       -o romfs/fonts/roboto30.bcfnt tools/fonts/Roboto-Regular.ttf
mkbcfnt -s 12   -w tools/fonts/charset.txt       -o romfs/fonts/roboto16.bcfnt tools/fonts/Roboto-Regular.ttf
