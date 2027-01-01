# build.sh <output.dll> [-D...] : the bosses of Kirby 64 (2000) in Deluxe. -DSHIP: without test parts
exec bash "$(dirname "$0")/../src_dx/build.sh" ../src_world/host/k64_host "$@"
