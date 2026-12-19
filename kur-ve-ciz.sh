#!/usr/bin/env bash
# Tek komut: derle -> plani ciz -> cikti/daire-maket.mp4 -> cikti/foy.jpg -> video ozeti.
# Kullanim: ./kur-ve-ciz.sh [plan dosyasi]     (varsayilan: plan.json)
set -euo pipefail

dur() {
    echo "" >&2
    echo "HATA: $1" >&2
    shift
    for satir in "$@"; do
        echo "  $satir" >&2
    done
    exit 1
}

# Plan yolunu, klasor degistirmeden once mutlak yola cevir.
PLAN="${1:-plan.json}"
if [ ! -f "$PLAN" ]; then
    dur "plan dosyasi bulunamadi: $PLAN" \
        "Ornek: ./kur-ve-ciz.sh ornekler/1+1-55m2.json"
fi
PLAN="$(cd "$(dirname "$PLAN")" && pwd)/$(basename "$PLAN")"

cd "$(dirname "$0")"

# 1. Gereksinimler
command -v ffmpeg >/dev/null 2>&1 || dur "ffmpeg bulunamadi." \
    "Linux:  sudo apt-get install ffmpeg" \
    "macOS:  brew install ffmpeg"
command -v ffprobe >/dev/null 2>&1 || dur "ffprobe bulunamadi (ffmpeg paketiyle gelir)."
# Not: cikti once degiskene alinir; "ffmpeg | grep -q" pipefail altinda SIGPIPE ile yanlis hata verir.
KODLAYICILAR="$(ffmpeg -hide_banner -encoders 2>/dev/null || true)"
if ! grep -q libx264 <<<"$KODLAYICILAR"; then
    dur "ffmpeg H.264 (libx264) kodlayicisi olmadan derlenmis." \
        "libx264 iceren bir ffmpeg kur (Linux: apt-get install ffmpeg, macOS: brew install ffmpeg)."
fi

# 2. Derle
echo "== 1/4 derleme"
./build.sh || dur "derleme basarisiz (yukaridaki derleyici mesajina bak)."

# 3. Ciz
mkdir -p cikti
VIDEO=cikti/daire-maket.mp4
FOY=cikti/foy.jpg
LOG=cikti/cizim.log
echo "== 2/4 cizim: $(basename "$PLAN")"
BASLA=$(date +%s)
if ! build/daire-turu --plan "$PLAN" --out "$VIDEO" 2>&1 | tee "$LOG"; then
    dur "cizim basarisiz." \
        "Mesaj 'JSON hatasi, satir N' ise: plan dosyasinda o satirda ya da hemen ustundeki satirda virgul/parantez/tirnak eksigini duzelt." \
        "Mesaj 'acikliklar[N] ...' ya da 'esyalar[N] ...' ise: o siradaki ogeyi duzelt (0'dan sayilir)."
fi
echo "cizim suresi: $(( $(date +%s) - BASLA )) sn"

# 4. Foy: videodan esit aralikli 6 kare, 3x2 izgara
echo "== 3/4 foy"
KARE=$(ffprobe -v error -select_streams v:0 -count_packets \
    -show_entries stream=nb_read_packets -of csv=p=0 "$VIDEO")
[ "${KARE:-0}" -gt 1 ] 2>/dev/null || dur "video okunamadi: $VIDEO"
SECIM=""
for i in 0 1 2 3 4 5; do
    SECIM+="eq(n\\,$(( i * (KARE - 1) / 5 )))+"
done
ffmpeg -v error -y -i "$VIDEO" \
    -vf "select='${SECIM%+}',scale=640:-1,tile=3x2:padding=4:color=black" \
    -frames:v 1 -q:v 3 "$FOY" || dur "foy olusturulamadi."
echo "foy: $FOY"

# 5. Ozet
echo "== 4/4 ozet"
ffprobe -v error -select_streams v:0 \
    -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames:format=duration,size \
    -of default=noprint_wrappers=1 "$VIDEO"
echo ""
echo "video: $VIDEO"
echo "foy:   $FOY"
if grep -q UYARI "$LOG"; then
    echo ""
    echo "DIKKAT: yuruyus denetimi uyari verdi (yukarida 'UYARI' satiri)."
    echo "  Kamera bir duvara ya da esyaya 0,5 m'den fazla yaklasiyor; video yine de uretildi."
    echo "  plan dosyasinda 'yol' noktalarini o engelden uzaklastirip tekrar calistir."
fi
