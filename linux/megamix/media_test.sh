#!/bin/sh
set -eu
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
dir="$work/local media"
mkdir -p "$dir/broken" "$dir/incomplete" "$dir/fake" "$dir/empty"
printf 'invalid' > "$dir/broken/tazz.mp4"
ffmpeg -hide_banner -nostdin -loglevel error -f lavfi -i "testsrc2=size=320x240:rate=24" \
    -f lavfi -i sine=f=220:sample_rate=48000 -t 4 -threads 2 -c:v mpeg4 -c:a aac "$dir/tazz.mp4"
ffmpeg -hide_banner -nostdin -loglevel error -f lavfi -i "color=c=red:size=640x360:rate=30" \
    -t 2 -c:v libvpx-vp9 -threads 2 "$dir/kane.webm"
ffmpeg -nostdin -loglevel error -i "$dir/tazz.mp4" -vn "$dir/override.wav"
cp "$dir/tazz.mp4" "$dir/QxuVYgf5Trk.mp4"
ffmpeg -hide_banner -nostdin -loglevel error -f lavfi -i sine=f=220:sample_rate=48000 \
    -t 0.002 "$dir/incomplete/tazz.wav"
# Simulate a decoder stuck probing an input. Keep the same PID when sleeping
# so the test exercises the SIGKILL path without spawning any grandchildren.
cat > "$dir/fake/ffmpeg" <<'EOF'
#!/bin/sh
trap '' TERM
: > "$NM_MEDIA_TEST_STARTED"
exec /bin/sleep 15
EOF
chmod +x "$dir/fake/ffmpeg"
"${CXX:-c++}" -std=c++20 -pthread -Wall -Wextra -Werror -O2 -I../../lib/N64ModernRuntime/thirdparty media.cpp library.cpp media_test.cpp -o "$work/test"
mkdir "$work/tools"
cat > "$work/tools/yt-dlp" <<'EOF'
#!/bin/sh
case "$*" in
    *QxuVYgf5Trk*) exec /bin/cp "$NM_TEST_MKV" clip.mkv ;;
    *) exec /bin/sleep 40 ;;
esac
EOF
chmod +x "$work/tools/yt-dlp"
ffmpeg -nostdin -loglevel error -i "$dir/tazz.mp4" -c copy "$dir/check.mkv"
PATH="$work/tools:$PATH" NM_TEST_MKV="$dir/check.mkv" "$work/test" "$dir"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O2 -I../../lib/N64ModernRuntime/thirdparty library.cpp library_test.cpp -o "$work/library"
"$work/library" "$work/library-profile"

# Exercise the installer with generated sources, never the remote endpoints.
python3 -B media_import.py tazz --file "$dir/tazz.mp4" --profile "$work/profile"
python3 -B media_import.py tazz --file "$dir/kane.webm" --profile "$work/profile"
cmp "$dir/tazz.mp4" "$work/profile/megamix/media/tazz.mp4"
test ! -e "$work/profile/megamix/media/tazz.webm"
if python3 -B media_import.py ddp --file "$dir/broken/tazz.mp4" --profile "$work/profile" 2>/dev/null; then
    echo "Malformed clip unexpectedly accepted" >&2
    exit 1
fi
python3 -B media_import.py ddp --file "$dir/kane.webm" --profile "$work/silent"
cmp "$dir/kane.webm" "$work/silent/megamix/media/ddp.webm"
test ! -e "$work/profile/megamix/media/ddp.mp4"
test ! -e "$work/profile/megamix/media/ddp.webm"
python3 -B media_import.py ddp --file "$dir/QxuVYgf5Trk.mp4" --profile "$work/profile"
cmp "$dir/QxuVYgf5Trk.mp4" "$work/profile/megamix/media/ddp.mp4"
echo "Megamix local import checks passed."
