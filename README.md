# ExpeditionPlanner

[English](#english) | [Русский](#русский)

---

## English

A **POEFixer (SDK v6)** plugin for **Path of Exile 2** that replaces the built-in expedition planner with a custom **poe.ninja**-powered Runeshape evaluator and explosive chain optimizer.

### Key Features

- **Live poe.ninja Price Check** — fetches PoE 2 Exchange API prices directly (with automatic league detection and `poe2scout` fallback).
- **Tiered Runeshape Overview** — displays Runeshapes sorted by tier (`S / A / B / Trash`) on map entry, with full recipe breakdown and manual per-station overrides (`Auto / Force / Skip`).
- **Custom Explosive Chain Planner**:
  - Guarantees inclusion of Runeshapes above your minimum price threshold.
  - Switches to a pure **Loot / Currency** chain when all Runeshapes are below threshold.
  - **Cluster Packing** — evaluates pair/triple centroids and ring offsets to cover multiple chests with a single explosive.
  - **Forward Circle Shifting** — shifts each blast circle toward the next step in the chain instead of dead-centering on a single chest, extending total reach.
  - **Separate Grand & Normal Profiles** + automatic scaling from map modifiers (explosive count, placement range, blast radius).
- **Customizable Target Weights** — Karui/Sealed chests, Rare Currency, Strongboxes, Currency chests, Relics, Other.
- **Large Map & 3D Ground Overlay** — chain path, numbered charges (`1..N`), blast radii, chest markers, and Runeshape tier badges.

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

Open `ExpeditionPlanner.sln` in Visual Studio (`Release | x64`) or build with MSBuild:

```powershell
MSBuild.exe ExpeditionPlanner.sln /p:Configuration=Release /p:Platform=x64
```

Output DLL: `x64\Release\Plugins\ExpeditionPlanner\ExpeditionPlanner.dll`.

---

## Русский

Плагин для **POEFixer (SDK v6)** под **Path of Exile 2**, который заменяет стандартный планировщик экспедиции и строит оптимальную цепочку взрывчатки с опорой на живые цены **poe.ninja**.

### Основные возможности

- **Прайс-чек с poe.ninja** — загрузка актуальных цен PoE 2 Exchange API (с автоматическим выбором лиги и фоллбэком на `poe2scout`).
- **Тиры Runeshape при входе на карту** — сортировка монолитов по тирам (`S / A / B / Trash`), настраиваемый минимальный порог цены, просмотр всех рецептов и ручное управление целью (`Авто / +Цель / Игнор`).
- **Собственный маршрутизатор цепи взрывчатки**:
  - все Runeshape дороже минимального порога обязательно включаются в маршрут;
  - если все Runeshape ниже порога («мусор»), цепь строится чисто по ценным сундукам и валюте;
  - **оптимизация кластеров** — накрывает одним кругом несколько сундуков с максимальным суммарным весом;
  - **смещение кругов вперёд** — не ставит круг в центр одиночной цели, а сдвигает его в сторону следующего шага цепи, экономя дистанцию;
  - **отдельные профили для Grand и обычных экспедиций** + автоучёт модов карты (радиус, дистанция, число бомб).
- **Настраиваемые веса целей** — замурованный сундук (Каруи), редкая валюта, ларцы/уники (`Strongbox`), валютный сундук, реликвии (`Relic`), прочее (`Other`).
- **Отрисовка на большой карте и 3D на земле** — линия цепи, нумерация зарядов `1..N`, круги радиуса взрыва, подсветка целей и тир-бейджи.

### Установка

#### Способ 1: через POEFixer (рекомендуется)
1. Откройте **POEFixer → Plugins → Plugin Manager → Add from GitHub**.
2. Вставьте ссылку: `https://github.com/Aloqq/ExpeditionPlanner`
3. Плагин скачается, установится и включится автоматически (обновления будут приходить сами).

#### Способ 2: вручную из Releases
1. Скачайте `ExpeditionPlanner.zip` со страницы [Releases](https://github.com/Aloqq/ExpeditionPlanner/releases/latest).
2. Распакуйте архив в корневую папку POEFixer (`Plugins\ExpeditionPlanner\ExpeditionPlanner.dll`).
3. Перезапустите POEFixer и включите **Expedition Planner** во вкладке **Plugins**.
