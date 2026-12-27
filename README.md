# ExpeditionPlanner

[English](#english) | [Русский](#русский)

---

## English

A **POEFixer (SDK v6)** plugin for **Path of Exile 2** that replaces the built-in expedition planner with a custom **poe.ninja**-powered Runeshape evaluator and explosive chain optimizer.

### Key Features

- **Live poe.ninja Price Check** — fetches PoE 2 Exchange API prices directly (with automatic league detection and `poe2scout` fallback).
- **Tiered Runeshape Overview** — displays Runeshapes sorted by tier (`S / A / B / Trash`) on map entry, with full recipe breakdown and manual per-station overrides (`Auto / Force / Skip`).
- **Custom Explosive Chain Planner**:
  - **Auto** prioritizes reachable Runeshapes by total recipe price. The target price controls routing. The map threshold only controls the FARM / SKIP banner.
  - **Rune stacking** targets remnants for ground loot. It prioritizes Opulence, new propagation slots and rune weights from Fixer. It skips chest detours and price thresholds. Click a station to see its recommended recipe, propagating runes and weight.
  - Switches to a pure **Loot / Currency** chain when all Runeshapes are below threshold.
  - **Cluster Packing** — evaluates pair/triple centroids and ring offsets to cover multiple chests with a single explosive.
  - **Forward Circle Shifting** — shifts each blast circle toward the next step in the chain instead of dead-centering on a single chest, extending total reach.
  - **Separate Grand & Normal Profiles** + automatic scaling from map modifiers (explosive count, placement range, blast radius).
- **Customizable Target Weights** — Karui/Sealed chests, Rare Currency, Strongboxes, Currency chests, Relics, Other.
- **Large Map & 3D Ground Overlay** — chain path, numbered charges (`1..N`), blast radii, chest markers, and Runeshape tier badges.

### Reading the compact panel

**On map** adds one recommended reward per available monolith, including skipped and below-threshold rewards. **On route** counts only rewards covered by the plan. A question mark flags missing prices. Chest contents and random drops are excluded from the price estimate. When there are no monoliths, the panel shows target counts.

- Click **Runes** or **Other targets** to fold a section. Fractions show planned targets out of all available targets. Click a reward to compare recipes or choose **Auto**, **Force** or **Skip**.
- **−** leaves a draggable button with the map estimate, or the charge count on maps without monoliths. Click it to restore the panel. **×** hides the panel. The ground guide still works during placement.
- The bottom row shows placed charges and the selected preset. The gear opens route details, guide options, prices and diagnostics. **Log** writes `config/route_debug.log`. Enable **Path diagnostics** to refresh the file automatically.
- Rune art loads from POEFixer’s local resources. If the selected recipe differs from Fixer’s choice, only the known anchor icon is shown. The panel works without icons.

### Installation

#### Option 1: via POEFixer (Recommended)
1. Open **POEFixer → Plugins → Plugin Manager → Add from GitHub**.
2. Paste: `https://github.com/Aloqq/ExpeditionPlanner`
3. The plugin will be installed and enabled automatically, with one-click updates.

#### Option 2: Manual Install
1. Download `ExpeditionPlanner.zip` from [Releases](https://github.com/Aloqq/ExpeditionPlanner/releases/latest).
2. Extract it into your root POEFixer folder (`Plugins\ExpeditionPlanner\ExpeditionPlanner.dll`).
3. Restart POEFixer and enable **Expedition Planner** under **Plugins**.

### Build from Source

Run the helper script (auto-detects Visual Studio MSBuild and MSVC toolset):

```powershell
.\build.ps1 -Test
```

Or open `ExpeditionPlanner.sln` in Visual Studio (`Release | x64`) / run MSBuild directly:

```powershell
MSBuild.exe ExpeditionPlanner.sln /p:Configuration=Release /p:Platform=x64
```

Output DLL: `x64\Release\Plugins\ExpeditionPlanner\ExpeditionPlanner.dll`.

The `-Test` flag (or `.\tests\Run.ps1` in an x64 Visual Studio developer PowerShell) runs offline unit tests for the route planner and loads the DLL with a simulated SDK host and ImGui.

### Security & Transparency

Third-party POEFixer plugins run as native DLLs, so you should always be able to verify what you run:

- **Automated GitHub Actions builds** — release archives are compiled directly from this repository on GitHub-hosted runners ([release workflow](.github/workflows/release.yml)), with **SHA-256 checksums** and **GitHub Build Provenance Attestations** (`gh attestation verify ExpeditionPlanner.zip -R Aloqq/ExpeditionPlanner`).
- **VirusTotal reports** — each release automatically uploads `ExpeditionPlanner.dll` and `ExpeditionPlanner.zip` to VirusTotal and links the public scan reports in the release notes.
- **Network access** — strictly read-only HTTPS `GET` requests to `poe.ninja` for PoE 2 exchange prices (via WinHTTP in `NinjaPricerClient.h`). No telemetry, no credentials, and no data is ever sent out.
- **File access** — reads/writes only `Plugins/ExpeditionPlanner/config/settings.json`, optional `config/route_debug.log`, local language JSON files, and POEFixer's local rune icon resources.
- **No obfuscation** — 100% open source; you can audit the code and rebuild the exact DLL yourself in one command (`.\build.ps1 -Test`).

---

## Русский

Плагин для **POEFixer (SDK v6)** под **Path of Exile 2**, который заменяет стандартный планировщик экспедиции и строит оптимальную цепочку взрывчатки с опорой на живые цены **poe.ninja**.

### Основные возможности

- **Прайс-чек с poe.ninja** — загрузка актуальных цен PoE 2 Exchange API (с автоматическим выбором лиги и фоллбэком на `poe2scout`).
- **Тиры Runeshape при входе на карту** — сортировка монолитов по тирам (`S / A / B / Trash`), настраиваемый минимальный порог цены, просмотр всех рецептов и ручное управление целью (`Авто / +Цель / Игнор`).
- **Собственный маршрутизатор цепи взрывчатки**:
  - **Авто** отдаёт приоритет достижимым монолитам по суммарной цене награды. Минимальная цена цели влияет на маршрут, а порог стоимости карты управляет только рекомендацией FARM / SKIP.
  - **Накопление рун** строит маршрут для добычи с монстров у монолитов. В приоритете Opulence, свободные слоты переноса и веса рун из Fixer. Режим не ведёт к сундукам и не отбрасывает монолиты по цене. Нажмите на награду, чтобы увидеть рекомендованный рецепт, руны переноса и вес.
  - если все Runeshape ниже порога («мусор»), цепь строится чисто по ценным сундукам и валюте;
  - **оптимизация кластеров** — накрывает одним кругом несколько сундуков с максимальным суммарным весом;
  - **смещение кругов вперёд** — не ставит круг в центр одиночной цели, а сдвигает его в сторону следующего шага цепи, экономя дистанцию;
  - **отдельные профили для Grand и обычных экспедиций** + автоучёт модов карты (радиус, дистанция, число бомб).
- **Настраиваемые веса целей** — замурованный сундук (Каруи), редкая валюта, ларцы/уники (`Strongbox`), валютный сундук, реликвии (`Relic`), прочее (`Other`).
- **Отрисовка на большой карте и 3D на земле** — линия цепи, нумерация зарядов `1..N`, круги радиуса взрыва, подсветка целей и тир-бейджи.

### Как читать компактную панель

**На карте** суммирует по одной рекомендованной награде с каждого доступного монолита, включая пропущенные и дешёвые награды. **В маршруте** учитывает только награды, которые охватывает план. Знак вопроса означает, что часть цен неизвестна. Содержимое сундуков и случайный лут в сумму не входят. Если монолитов нет, панель показывает количество целей.

- Нажмите на заголовок **Руны** или **Другие цели**, чтобы свернуть раздел. Дробь показывает, сколько доступных целей попало в маршрут. Клик по награде открывает рецепты и выбор **Авто**, **+Цель** или **Игнор**.
- **−** оставляет на экране подвижную кнопку с оценкой карты. На картах без монолитов она показывает число зарядов. Клик по кнопке возвращает окно. **×** скрывает панель. Подсказки на земле при расстановке продолжают работать.
- Внизу видны число установленных зарядов и выбранный режим. В меню с шестерёнкой находятся детали маршрута, настройки подсказок, цены и диагностика. Кнопка **Лог** сохраняет снимок в `config/route_debug.log`. Для автоматического обновления файла включите диагностику путей.
- Иконки рун загружаются из локальных ресурсов POEFixer. Если планировщик и Fixer выбрали разные рецепты, отображается только значок известной якорной руны. Панель работает и без иконок.

### Установка

#### Способ 1: через POEFixer (рекомендуется)
1. Откройте **POEFixer → Plugins → Plugin Manager → Add from GitHub**.
2. Вставьте ссылку: `https://github.com/Aloqq/ExpeditionPlanner`
3. Плагин скачается, установится и включится автоматически (обновления будут приходить сами).

#### Способ 2: вручную из Releases
1. Скачайте `ExpeditionPlanner.zip` со страницы [Releases](https://github.com/Aloqq/ExpeditionPlanner/releases/latest).
2. Распакуйте архив в корневую папку POEFixer (`Plugins\ExpeditionPlanner\ExpeditionPlanner.dll`).
3. Перезапустите POEFixer и включите **Expedition Planner** во вкладке **Plugins**.

### Безопасность и прозрачность

Сторонние плагины POEFixer работают как нативные DLL, поэтому сборка и поведение плагина сделаны максимально прозрачными:

- **Автосборка в GitHub Actions** — релизные архивы собираются не вручную, а напрямую на серверах GitHub из этого репозитория ([release workflow](.github/workflows/release.yml)), с публикацией **SHA-256** и криптографического подтверждения сборки (**GitHub Build Provenance Attestation**).
- **Отчёты VirusTotal** — при каждом релизе `ExpeditionPlanner.dll` и `ExpeditionPlanner.zip` автоматически отправляются в VirusTotal, а ссылки на отчёты прикладываются прямо в описание релиза.
- **Доступ к сети** — только HTTPS `GET`-запросы на `poe.ninja` за ценами PoE 2 (`NinjaPricerClient.h`). Никакой телеметрии, отправки файлов или данных аккаунта.
- **Доступ к файлам** — только конфиг `Plugins/ExpeditionPlanner/config/settings.json`, опциональный лог `config/route_debug.log`, файлы локализации и локальные иконки рун POEFixer.
- **Сборка из исходников в 1 команду** — код полностью открыт и без обфускации; пересобрать DLL и прогнать тесты локально можно командой `.\build.ps1 -Test`.
