#!/bin/bash
# Chạy thử app trên máy dựng, chụp màn hình từng động tác vào thư mục $2: thu.sh <app> <thư mục> [meo <app 3 bé>]
app="$1"; ra="$2"; ma=vn.meochuot.app; cac="100 9 6"; if [ "$3" = meo ]; then ma=vn.meochuot.meoden; cac=100; fi; mkdir -p "$ra"; cd "$(dirname "$0")"; clang++ -O2 -w thu.cpp -o /tmp/thu -framework ApplicationServices
loi=0; kt() { if [ "$2" = "$3" ]; then echo "ĐẠT  $1"; else echo "HỎNG $1 (được $2, cần $3)"; loi=1; fi; }
song() { pgrep -x MeoChuot | wc -l | tr -d ' '; }
chup() { screencapture -x "$ra/$1.png"; }
system_profiler SPDisplaysDataType | grep -i resol; sw_vers -productVersion; uname -m
defaults delete $ma 2>/dev/null; open "$app"; sleep 5; chup loichao; /tmp/thu go 36 cho 1; chup loichao-xong
osascript -e 'tell application "System Events" to tell process "MeoChuot" to click menu bar item 1 of menu bar 1' >/dev/null 2>&1 & sleep 3; chup menu; /tmp/thu go 125 go 124 cho .5; chup menu-be; /tmp/thu go 53 go 53 cho .5
osascript -e 'tell application "System Events" to tell process "MeoChuot" to get name of menu items of menu 1 of menu bar item 1 of menu bar 1'
kt "đã lưu lời chào" "$(defaults read $ma DaChao)" 1; /tmp/thu phim 12 cho 1; kt "tắt sau lời chào" "$(song)" 0; pkill -x MeoChuot
for be in $cac; do
  defaults write $ma Be -int $be; open "$app"; sleep 4; kt "mở bé $be" "$(song)" 1
  /tmp/thu di 300,300,.2 cho 1; chup $be-1dung
  /tmp/thu di 700,320,2.2 & sleep 1.2; chup $be-2di; wait $!
  /tmp/thu di 250,300,.2 cho .6 di 900,340,.55 di 300,340,.55 di 900,340,.55 & sleep 1.5; chup $be-3nhanh; wait $!
  /tmp/thu cho .5 bam & sleep .7; chup $be-4dap; wait $!
  /tmp/thu cuon 14 & sleep .7; chup $be-5cuon; wait $!
  /tmp/thu cho 1 keo 500,340,1 & sleep 1.5; chup $be-6keo; wait $!
  /tmp/thu vong 4 & sleep 2.6; chup $be-7chieu; sleep 1.2; chup $be-7b; wait $!; chup $be-8choang; sleep 1.2; chup $be-9ngat; sleep 1; chup $be-9b
  sleep 6; ps -o %cpu=,rss= -p "$(pgrep -x MeoChuot)" | sed "s/^/bé $be: %CPU trung bình, RAM KB: /"
  if [ $be = 100 ]; then
    sleep 5; chup $be-ngu; top -l 2 -s 2 -pid "$(pgrep -x MeoChuot)" -stats cpu | tail -1 | sed 's/^/lúc ngủ %CPU: /'; sample MeoChuot 2 -file /tmp/ngu.txt >/dev/null 2>&1; echo '--- lúc ngủ tốn ở'; sed -n '/Sort by top/,$p' /tmp/ngu.txt | head -6
    /tmp/thu di 420,420,.4 & top -l 2 -s 2 -pid "$(pgrep -x MeoChuot)" -stats cpu | tail -1 | sed 's/^/vừa dậy %CPU: /'; wait
    /tmp/thu phai3 cho .8; chup $be-an; /tmp/thu cho .5 phai3 cho .8; chup $be-hien
    /tmp/thu phim 46 cho .5; chup $be-nghi; kt "tạm nghỉ vẫn còn chạy" "$(song)" 1; /tmp/thu phim 46 cho .8; chup $be-choilai
    cp -R "$app" /tmp/Moi.app; open -n /tmp/Moi.app; sleep 3; kt "bản mới thay bản cũ" "$(song)" 1
  fi
  /tmp/thu phim 12 cho 1; kt "Control+Option+Q tắt hẳn bé $be" "$(song)" 0; pkill -x MeoChuot; sleep .5
done
if [ "$3" = meo ]; then defaults write vn.meochuot.app DaChao -bool YES; open "$4"; sleep 3; open "$app"; sleep 3; kt "bản mèo thay bản 3 bé" "$(song)$(pgrep -fl MeoChuot | grep -c MeoDen.app)" 11; open "$4"; sleep 3; kt "bản 3 bé thay bản mèo" "$(song)$(pgrep -fl MeoChuot | grep -c MeoDen.app)" 10; pkill -x MeoChuot; fi
ls ~/Library/Logs/DiagnosticReports 2>/dev/null | grep -i meochuot && loi=1
exit $loi
