#!/bin/bash
# Chạy thử app trên máy dựng, chụp màn hình từng động tác vào thư mục $2: thu.sh <MeoChuot.app> <thư mục>
app="$1"; ra="$2"; mkdir -p "$ra"; cd "$(dirname "$0")"; clang++ -O2 -w thu.cpp -o /tmp/thu -framework ApplicationServices
loi=0; kt() { if [ "$2" = "$3" ]; then echo "ĐẠT  $1"; else echo "HỎNG $1 (được $2, cần $3)"; loi=1; fi; }
song() { pgrep -x MeoChuot | wc -l | tr -d ' '; }
chup() { screencapture -x "$ra/$1.png"; }
system_profiler SPDisplaysDataType | grep -i resol; sw_vers -productVersion; uname -m
defaults write vn.meochuot.app DaChao -bool YES
for be in 100 9 6; do
  defaults write vn.meochuot.app Be -int $be; open "$app"; sleep 4; kt "mở bé $be" "$(song)" 1
  /tmp/thu di 300,300,.2 cho 1; chup $be-1dung
  /tmp/thu di 700,320,2.2 & sleep 1.2; chup $be-2di; wait $!
  /tmp/thu di 250,300,.2 cho .6 di 900,340,.55 di 300,340,.55 di 900,340,.55 & sleep 1.5; chup $be-3nhanh; wait $!
  /tmp/thu cho .5 bam & sleep .7; chup $be-4dap; wait $!
  /tmp/thu cuon 14 & sleep .7; chup $be-5cuon; wait $!
  /tmp/thu cho 1 keo 500,340,1 & sleep 1.5; chup $be-6keo; wait $!
  /tmp/thu vong 2.6 & sleep 2.4; chup $be-7chieu; wait $!; sleep 1; chup $be-8choang; sleep 1.7; chup $be-9ngat
  sleep 5; ps -o %cpu=,rss= -p "$(pgrep -x MeoChuot)" | sed "s/^/bé $be: %CPU trung bình, RAM KB: /"
  if [ $be = 100 ]; then
    sleep 5; chup $be-ngu; top -l 2 -s 2 -pid "$(pgrep -x MeoChuot)" -stats cpu | tail -1 | sed 's/^/lúc ngủ %CPU: /'
    /tmp/thu di 420,420,.4 & top -l 2 -s 2 -pid "$(pgrep -x MeoChuot)" -stats cpu | tail -1 | sed 's/^/vừa dậy %CPU: /'; wait
    /tmp/thu phai3 cho .8; chup $be-an; /tmp/thu cho .5 phai3 cho .8; chup $be-hien
    /tmp/thu phim 46 cho .5; chup $be-nghi; kt "tạm nghỉ vẫn còn chạy" "$(song)" 1; /tmp/thu phim 46 cho .8; chup $be-choilai
    cp -R "$app" /tmp/Moi.app; open -n /tmp/Moi.app; sleep 3; kt "bản mới thay bản cũ" "$(song)" 1
  fi
  /tmp/thu phim 12 cho 1; kt "Control+Option+Q tắt hẳn bé $be" "$(song)" 0; pkill -x MeoChuot; sleep .5
done
ls ~/Library/Logs/DiagnosticReports 2>/dev/null | grep -i meochuot && loi=1
exit $loi
