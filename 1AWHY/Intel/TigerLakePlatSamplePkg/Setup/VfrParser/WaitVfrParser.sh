FILE="$1/Build/VfrPostAutoGenLock.txt"
set echo off
while true
do
if ! test -f "$FILE"; then
    break;
fi
echo "Waiting VfrParser..."
sleep 5
done
