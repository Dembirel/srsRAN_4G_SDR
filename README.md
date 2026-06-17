# srsRAN 4G SDR B200 Stand

Дипломная SDR-сборка srsRAN 4G для запуска LTE eNB/EPC/UE через UHD и USRP B200/B210. В eNB добавлено Dear ImGui KPI-окно, чтобы во время подключения UE видеть живые метрики.

Полная инструкция находится в [README_SDR.md](README_SDR.md).

## Быстрый Старт

Установить зависимости:

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake pkg-config git python3 \
  libfftw3-dev libmbedtls-dev libsctp-dev libconfig++-dev libpcsclite-dev \
  libboost-program-options-dev libboost-system-dev libboost-test-dev \
  libuhd-dev uhd-host libsdl2-dev
```

Скачать UHD images на целевой машине:

```bash
mkdir -p uhd_images
/usr/libexec/uhd/utils/uhd_images_downloader.py \
  --types 'b2xx_(common_fw_default|b200_fpga_default|b210_fpga_default)' \
  --install-location "$PWD/uhd_images" \
  --yes
```

Проверить USRP и вписать serial-ы в `configs/sdr/enb.conf` и `configs/sdr/ue.conf`, если на одном ПК используется две B200:

```bash
export UHD_IMAGES_DIR="$PWD/uhd_images"
uhd_find_devices
```

Собрать:

```bash
cmake -S . -B build
cmake --build build --target srsepc srsenb srsue -j"$(nproc)"
```

Запускать в трех терминалах:

```bash
sudo build/srsepc/src/srsepc configs/sdr/epc.conf
```

```bash
export UHD_IMAGES_DIR="$PWD/uhd_images"
sudo env UHD_IMAGES_DIR="$UHD_IMAGES_DIR" DISPLAY="$DISPLAY" XDG_RUNTIME_DIR="$XDG_RUNTIME_DIR" \
  build/srsenb/src/srsenb configs/sdr/enb.conf \
  --enb_files.rr_config="$PWD/configs/sdr/rr.conf" \
  --enb_files.rb_config="$PWD/configs/sdr/rb.conf" \
  --enb_files.sib_config="$PWD/configs/sdr/sib.conf"
```

```bash
sudo ip netns del ue1 2>/dev/null || true
sudo ip netns add ue1
sudo ip netns exec ue1 ip link set lo up

export UHD_IMAGES_DIR="$PWD/uhd_images"
sudo env UHD_IMAGES_DIR="$UHD_IMAGES_DIR" build/srsue/src/srsue configs/sdr/ue.conf
```

Успешный UE attach выглядит так:

```text
Network attach successful. IP: 172.16.0.2
```

## Не Коммитить

`build/`, `run_logs/`, `uhd_images/`, `imgui.ini`, логи, метрики и core dumps являются локальными артефактами и игнорируются через `.gitignore`.

## Upstream

Основа проекта - srsRAN 4G. Лицензия и оригинальные уведомления сохранены в `LICENSE`, `COPYRIGHT` и исходных файлах.
