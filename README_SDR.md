# srsRAN 4G SDR: сборка, запуск и проверка трафика

Этот репозиторий содержит SDR-версию дипломного стенда на базе `srsRAN 4G` для работы с `USRP B200/B210` через `UHD`.

Цель репозитория: чтобы на любом другом ПК можно было:

- собрать проект с нуля;
- запустить `EPC`, `eNB` и `UE`;
- увидеть новое окно мониторинга;
- проверить attach;
- прогнать `ping` и `iperf3`.

## Что Было Сделано

В этой ветке доработана именно SDR-версия стенда.

Основные изменения:

- перенесено новое окно `Dear ImGui`, аналогичное доработанной `ZMQ`-версии;
- добавлены вкладки `Сводка eNB` и `Монитор абонентов`;
- добавлены графики `DL`, `UL`, `Задержка`, `BLER`, `CQI`, `HARQ ReTX`;
- добавлен вывод `RSRP` и `RSRQ`;
- добавлена таблица по каждому активному `UE` с основными метриками;
- данные `RSRP/RSRQ` берутся не из заглушек, а из штатного `LTE Measurement Report`;
- для этого доработаны конфиги измерений в `configs/sdr/rr.conf`;
- доработан прием и сохранение метрик на стороне `eNB`;
- доработан вывод этих метрик в окне визуализации.

Ключевые файлы:

- `configs/sdr/enb.conf` - конфиг базовой станции;
- `configs/sdr/epc.conf` - конфиг EPC;
- `configs/sdr/ue.conf` - конфиг абонента;
- `configs/sdr/rr.conf` - конфиг измерений и radio resource settings;
- `srsenb/src/metrics_imgui.cc` - отрисовка нового окна;
- `srsenb/src/stack/rrc/rrc_ue.cc` - обработка `Measurement Report` и сохранение `RSRP/RSRQ`;
- `srsue/src/stack/rrc/rrc_meas.cc` - измерения и фильтрация на стороне `UE`.

## Как Получаются RSRP и RSRQ

В стандартном сценарии `srsRAN` measurements часто связываются с handover-событиями. В этой работе механизм был использован шире: для регулярного получения serving-cell измерений и вывода их в окно мониторинга.

Что сделано в `configs/sdr/rr.conf`:

- включен `ho_active = true;`
- добавлен `eventA = 1`
- оставлен `eventA = 3`
- настроены фильтры:
  - `rsrq_config = 4;`
  - `rsrp_config = 4;`

Практический смысл:

- `ho_active = true` включает путь конфигурирования measurement logic;
- `A1` используется как штатный механизм, чтобы `UE` регулярно слал measurement reports;
- `trigger_quant = "RSRP"` задает условие срабатывания по `RSRP`;
- в самом отчете приходят данные serving cell, включая `RSRP` и `RSRQ`;
- `hysteresis = 0` уменьшает мертвую зону;
- `report_interv = 120` и `report_amount = 64` позволяют получать серию отчетов, а не разовый handover-trigger.

## Что Нужно Для Работы

Минимально:

- Linux ПК, желательно Ubuntu;
- `USRP B200` или `B210` для `eNB`;
- `USRP B200` или `B210` для `UE`, если абонент тоже SDR;
- `USB 3.0` крайне желателен;
- антенны или кабельное соединение с аттенюаторами;
- установленный `UHD`.

Если `eNB` и `UE` запускаются на одном ПК, лучше использовать разные `serial` в конфигах.

## Структура Репозитория

- `configs/sdr/` - готовые конфиги SDR-стенда;
- `uhd_images/` - локальные UHD images для быстрого запуска на другой машине;
- `build_trial.sh` - вспомогательный скрипт сборки;
- `third_party/imgui/` - исходники `Dear ImGui`, нужные для GUI.

## Зависимости

Проверялось на Ubuntu. Для других Linux-дистрибутивов имена пакетов могут немного отличаться.

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake pkg-config git python3 \
  libfftw3-dev libmbedtls-dev libsctp-dev libconfig++-dev libpcsclite-dev \
  libboost-program-options-dev libboost-system-dev libboost-test-dev \
  libuhd-dev uhd-host \
  libsdl2-dev \
  iperf3
```

## UHD Images

В репозитории уже лежит папка `uhd_images/`. На новой машине удобно сразу использовать ее.

Перед запуском:

```bash
cd /path/to/srsRAN_4G_SDR
export UHD_IMAGES_DIR="$PWD/uhd_images"
```

Проверка устройств:

```bash
uhd_find_devices
uhd_usrp_probe --args "type=b200"
```

Если надо скачать images заново:

```bash
mkdir -p uhd_images
/usr/libexec/uhd/utils/uhd_images_downloader.py \
  --types 'b2xx_(common_fw_default|b200_fpga_default|b210_fpga_default)' \
  --install-location "$PWD/uhd_images" \
  --yes
```

Если путь другой:

```bash
which uhd_images_downloader.py
find /usr -name uhd_images_downloader.py 2>/dev/null
```

## Настройка Под Свои SDR

Открой:

- `configs/sdr/enb.conf`
- `configs/sdr/ue.conf`

Если устройств два, лучше явно указать `serial`.

Пример:

```ini
# configs/sdr/enb.conf
device_name = UHD
device_args = type=b200,serial=<ENB_SERIAL>

# configs/sdr/ue.conf
device_name = UHD
device_args = type=b200,serial=<UE_SERIAL>
```

Сейчас в репозитории уже стоит пример с явными `serial`, поэтому на другом ПК эти значения почти наверняка придется заменить на свои.

## Чистая Сборка С Нуля

```bash
git clone git@github.com:Dembirel/srsRAN_4G_SDR.git
cd srsRAN_4G_SDR
export UHD_IMAGES_DIR="$PWD/uhd_images"
rm -rf build
cmake -S . -B build -DENABLE_UHD=ON -DENABLE_ZEROMQ=OFF
cmake --build build --target srsepc srsenb srsue -j"$(nproc)"
```

Проверка, что собралось именно новое окно:

```bash
strings build/srsenb/src/srsenb | grep -E 'Сводка eNB|Монитор абонентов|HARQ ReTX|RSRP|RSRQ'
```

Если строки находятся, значит собирается новый `srsenb`, а не старый бинарник.

Проверка опций CMake:

```bash
cmake -LA -N build | grep -E 'ENABLE_UHD|ENABLE_ZEROMQ'
```

Ожидается:

```text
ENABLE_UHD:BOOL=ON
ENABLE_ZEROMQ:BOOL=OFF
```

## Подготовка ОС

Иногда перед запуском полезно сделать:

```bash
sudo sysctl -w vm.overcommit_memory=1
```

Для SDR-режима также желательно включить `performance governor`:

```bash
sudo bash -c 'for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do echo performance > "$g" 2>/dev/null || true; done'
```

Очистка от старых процессов:

```bash
sudo pkill -f srsepc 2>/dev/null || true
sudo pkill -f srsenb 2>/dev/null || true
sudo pkill -f srsue 2>/dev/null || true
sudo pkill iperf3 2>/dev/null || true
sudo ip netns del ue1 2>/dev/null || true
sudo ip tuntap del name tun_srsue mode tun 2>/dev/null || true
```

## Запуск Стенда

Нужно три терминала.

### 1. EPC

```bash
cd /path/to/srsRAN_4G_SDR
sudo build/srsepc/src/srsepc configs/sdr/epc.conf
```

Успешный запуск обычно содержит:

```text
HSS Initialized.
MME Initialized.
SP-GW Initialized.
```

### 2. eNB

```bash
cd /path/to/srsRAN_4G_SDR
export UHD_IMAGES_DIR="$PWD/uhd_images"

sudo env UHD_IMAGES_DIR="$UHD_IMAGES_DIR" DISPLAY="$DISPLAY" XDG_RUNTIME_DIR="$XDG_RUNTIME_DIR" \
  build/srsenb/src/srsenb configs/sdr/enb.conf \
  --enb_files.rr_config="$PWD/configs/sdr/rr.conf" \
  --enb_files.rb_config="$PWD/configs/sdr/rb.conf" \
  --enb_files.sib_config="$PWD/configs/sdr/sib.conf"
```

После запуска должно открыться окно `Dear ImGui`.

В нем должны быть:

- вкладка `Сводка eNB`
- вкладка `Монитор абонентов`
- показатели `RSRP`, `RSRQ`, `CQI`, `BLER`, `HARQ ReTX`

### 3. UE

```bash
sudo ip netns del ue1 2>/dev/null || true
sudo ip netns add ue1
sudo ip netns exec ue1 ip link set lo up

cd /path/to/srsRAN_4G_SDR
export UHD_IMAGES_DIR="$PWD/uhd_images"

sudo env UHD_IMAGES_DIR="$UHD_IMAGES_DIR" \
  build/srsue/src/srsue configs/sdr/ue.conf
```

Признаки успешного attach:

```text
Found Cell
Found PLMN
RRC Connected
Network attach successful. IP: 172.16.0.2
```

Проверка интерфейса:

```bash
sudo ip netns exec ue1 ip addr
```

Обычно у `UE` будет `172.16.0.2`, а сторона `EPC/SPGW` доступна как `172.16.0.1`.

## Проверка Связности

После attach:

```bash
sudo ip netns exec ue1 ping -c 3 172.16.0.1
```

Если attach есть, но `ping` не проходит, это уже отдельная проблема user-plane, а не RRC attach.

## Проверка Трафика Через iperf3

Если порт занят или ранее был системный `iperf3`, сначала очистить:

```bash
sudo systemctl disable --now iperf3 2>/dev/null || true
sudo pkill iperf3 2>/dev/null || true
```

### UL: UE отправляет данные в EPC

На хосте:

```bash
iperf3 -s
```

Из `UE`:

```bash
sudo ip netns exec ue1 iperf3 -c 172.16.0.1 -t 30
```

### DL: EPC отправляет данные в UE

На хосте:

```bash
iperf3 -s
```

Из `UE`:

```bash
sudo ip netns exec ue1 iperf3 -c 172.16.0.1 -R -t 30
```

Важно:

- `172.16.0.2` обычно адрес самого `UE`;
- `172.16.0.1` обычно сторона `EPC`;
- `Connection refused` почти всегда значит, что на целевом адресе не запущен `iperf3 -s`.

## Остановка Стенда

```bash
sudo pkill -f srsue 2>/dev/null || true
sudo pkill -f srsenb 2>/dev/null || true
sudo pkill -f srsepc 2>/dev/null || true
sudo pkill iperf3 2>/dev/null || true
sudo ip netns del ue1 2>/dev/null || true
sudo ip tuntap del name tun_srsue mode tun 2>/dev/null || true
```

После этого `USRP` можно отключать.

## Частые Проблемы

### `No UHD Devices Found`

Проверь:

- подключено ли устройство;
- используется ли `USB 3.0`;
- видит ли устройство `uhd_find_devices`;
- не занято ли оно уже запущенным процессом;
- правильно ли указан `serial`.

### Старое окно вместо нового

Обычно это значит, что запущен старый бинарник или проект не был пересобран после изменений.

Сделай:

```bash
rm -rf build
cmake -S . -B build -DENABLE_UHD=ON -DENABLE_ZEROMQ=OFF
cmake --build build --target srsenb -j"$(nproc)"
```

И проверь:

```bash
strings build/srsenb/src/srsenb | grep -E 'Сводка eNB|Монитор абонентов'
```

### `RSRP/RSRQ = N/A`

Проверь:

- что `srsenb` запущен именно с `--enb_files.rr_config="$PWD/configs/sdr/rr.conf"`;
- что в `rr.conf` включен `ho_active = true;`;
- что в `meas_report_desc` есть `eventA = 1`;
- что `UE` реально прошел attach и отправляет measurement reports.

### UE видит соту, но attach не проходит

Проверь:

- кабели, антенны, аттенюаторы;
- `tx_gain` и `rx_gain`;
- что `eNB` и `UE` работают на одной паре `EARFCN`;
- что `IMSI/K/OPC` в `ue.conf` согласованы с `user_db.csv`.

### `Connection refused` при `iperf3`

Это не ошибка LTE-attach. Это почти всегда означает, что `iperf3`-сервер не запущен на нужной стороне.

## Что Желательно Не Коммитить

- `build/`
- `run_logs/`
- `imgui.ini`
- временные логи из `/tmp`
- дампы `pcap`, если они локальные

## Итог

Этот репозиторий уже содержит:

- исходники SDR-стенда;
- новое окно мониторинга;
- конфиги для `EPC/eNB/UE`;
- настройку measurement reports для `RSRP/RSRQ`;
- инструкции по сборке и запуску;
- базовые команды для проверки трафика.

Если на другой машине установлен `UHD`, видны `USRP`, и в конфигах подставлены правильные `serial`, стенд можно собрать и запустить по инструкциям выше без обращения к исходному ZMQ-проекту.
