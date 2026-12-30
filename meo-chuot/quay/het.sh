#!/bin/sh
# Quay một bé rồng: ./het.sh <thư mục chứa rong3d/> <mã bé>. Cần node + playwright, python3 + pillow + numpy.
# Mã 0-6: bảy bé gốc; từ 7: giống lai (GIONG[mã - 7]). Quay xong thêm bé vào BES (rong.h) và app.rc.
set -e
cd "$(dirname "$0")"; tam="$(mktemp -d)"
O='{"W":270,"H":192,"ox":135,"oy":172,"px":36}'
node may.cjs "$1" "$tam" "$2" '[["di",16]]' "$O" & node may.cjs "$1" "$tam" "$2" '[["bay",16]]' "$O" &
node may.cjs "$1" "$tam" "$2" '[["dung",12],["ngoi",22],["ngu",12],["ngoixuong",16],["nguxuong",20],["dap",26],["choang",24],["ngat",26],["nam",10]]' "$O"; wait
python3 -I goi.py "$tam" ../rong "$2"
rm -r "$tam"
