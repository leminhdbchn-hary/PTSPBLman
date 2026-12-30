#!/bin/sh
# Quay một bé rồng: ./het.sh <thư mục chứa rong3d/> <mã bé>. Cần node + playwright, python3 + pillow + numpy.
# Mã 0-6: bảy bé gốc; từ 7: giống lai (GIONG[mã - 7]). Quay xong thêm bé vào BES (rong.h) và app.rc.
set -e
cd "$(dirname "$0")"; tam="$(mktemp -d)"
node may.cjs "$1" "$tam" "$2" '[["dung",12],["ngoi",22],["ngu",12],["ngoixuong",12],["nguxuong",14],["chay",20],["dap",18],["lan",40],["xoay",7]]' '{"W":300,"H":240,"ox":140,"oy":218,"px":45}'
python3 -I goi.py "$tam" ../rong "$2"
rm -r "$tam"
