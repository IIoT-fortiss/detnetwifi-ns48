#!/bin/bash
# install.sh — copies detnetwifi files into an existing ns-3.48 tree

set -e

NS3_DIR="${1:-}"

if [ -z "$NS3_DIR" ]; then
  echo "Usage: $0 <path-to-ns-3.48>"
  echo "Example: $0 /home/user/ns-3.48"
  exit 1
fi

if [ ! -f "$NS3_DIR/CMakeLists.txt" ] || [ ! -d "$NS3_DIR/src/wifi" ]; then
  echo "Error: '$NS3_DIR' does not look like an ns-3.48 root directory."
  exit 1
fi

REPO_DIR="$(cd "$(dirname "$0")" && pwd)"

echo "Installing detnetwifi into $NS3_DIR ..."

# 1. Add the tsnwifi module
echo "  -> Copying src/tsnwifi module ..."
cp -r "$REPO_DIR/src/tsnwifi" "$NS3_DIR/src/tsnwifi"

# 2. Overwrite modified wifi model files
echo "  -> Patching src/wifi/model ..."
cp "$REPO_DIR/src/wifi/model/"*.cc "$NS3_DIR/src/wifi/model/"
cp "$REPO_DIR/src/wifi/model/"*.h  "$NS3_DIR/src/wifi/model/"

# 3. Overwrite modified wifi helper files
echo "  -> Patching src/wifi/helper ..."
cp "$REPO_DIR/src/wifi/helper/"*.cc "$NS3_DIR/src/wifi/helper/"
cp "$REPO_DIR/src/wifi/helper/"*.h  "$NS3_DIR/src/wifi/helper/"

# 4. Copy FTM map files
echo "  -> Copying src/wifi/ftm_map ..."
mkdir -p "$NS3_DIR/src/wifi/ftm_map"
cp "$REPO_DIR/src/wifi/ftm_map/"* "$NS3_DIR/src/wifi/ftm_map/"

# 5. Copy scratch examples
echo "  -> Copying scratch examples ..."
for d in "$REPO_DIR/scratch"/*/; do
  name="$(basename "$d")"
  cp -r "$d" "$NS3_DIR/scratch/$name"
done

echo ""
echo "Done. Now configure and build ns-3.48:"
echo "  cd $NS3_DIR"
echo "  ./ns3 configure --enable-examples --enable-tests"
echo "  ./ns3 build"
