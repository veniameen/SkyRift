<p align="center">
  <img src="Media/SkyRift.svg" alt="SkyRift — Разлом небес" width="100%">
</p>

<p align="center"><b>Дуэль от третьего лица в стиле дунхуа</b><br>
Unreal Engine 5.8　·　Один игрок　·　Клавиатура и мышь</p>

<p align="center">
  <a href="https://github.com/veniameen/SkyRift/releases/download/v0.1.0-mac/SkyRift-macOS-AppleSilicon.zip"><b>↓ Скачать для Mac · 1,65 ГБ</b></a>　 |　 <a href="https://raw.githubusercontent.com/veniameen/SkyRift/main/Media/SkyRift-web.mp4"><b>↓ Ролик · MP4, 20 с</b></a>　 |　 <a href="#управление">Управление</a>
</p>

<a href="https://raw.githubusercontent.com/veniameen/SkyRift/main/Media/SkyRift-web.mp4"><img src="Media/duel.webp" width="100%" alt="Игра в движении. Парирование, золотой дракон, воздушная волна и раскол планеты"></a>

На другом конце двора под цветущим деревом ждёт Страж. Можно осмотреть храм, выбрать дистанцию и самому начать бой. Страж вступает в бой, если подойти близко или выстрелить. Когда его печать слабеет, он меняет облик и поднимается над крышами.

**Цель — разрушить печать и попасть в Стража завершающим разломом.** Время дуэли не ограничено. Можно остаться на земле или взлететь вслед за противником.

## Скачать и запустить

| Сборка | Система | Загрузка |
| --- | --- | --- |
| SkyRift · 0.1.0 | macOS 14+ · Apple Silicon | [Скачать ZIP](https://github.com/veniameen/SkyRift/releases/download/v0.1.0-mac/SkyRift-macOS-AppleSilicon.zip) · [SHA-256](https://github.com/veniameen/SkyRift/releases/download/v0.1.0-mac/SHA256.txt) |

1. Распакуйте ZIP и переместите **SkyRift.app** в «Программы». Unreal Editor для игры не нужен.
2. Откройте приложение. Нажмите **Enter**, чтобы выйти во двор.
3. Используйте **P**, чтобы приостановить бой и открыть подсказки.

Это тестовая сборка с локальной подписью. Она не проходила нотарификацию Apple, поэтому macOS может заблокировать первый запуск. [Справка Apple](https://support.apple.com/102445) · [Описание выпуска](https://github.com/veniameen/SkyRift/releases/tag/v0.1.0-mac)

<details>
<summary>Более детальные тени и объёмный туман на мощном Mac</summary>

По умолчанию используется профиль Balanced. Для запуска Cinematic в окне 1920 × 1080 закройте игру и выполните в Терминале

```bash
open -n "/Applications/SkyRift.app" --args -windowed -ResX=1920 -ResY=1080 -RiftQuality=Cinematic
```

</details>

## Дуэль

<img src="Media/hero.jpg" alt="Герой перед разломом" width="49%"> <img src="Media/guardian.jpg" alt="Вторая форма Стража" width="49%">

### I　Двор храма

Короткое нажатие выпускает лёгкий удар. Для тяжёлого копья задержите кнопку примерно на полсекунды. Копьё пробивает обычный блок Стража. Точное отражение даёт энергию для лотоса.

<img src="Media/strike.jpg" alt="Разлом расходится из точки попадания" width="49%"> <img src="Media/ascent.jpg" alt="Страж собирает огненные копья" width="49%">

### II　Над крышами

Когда остаётся меньше 55% печати, Страж взлетает. Алую волну нельзя остановить блоком. Следите за высотой светящейся кромки и пройдите выше или ниже неё.

<img src="Media/wave.jpg" alt="Уход над красной волной" width="49%"> <img src="Media/eclipse.jpg" alt="Финальный разрез проходит через планету" width="49%">

### III　Разлом

Когда печать опустеет, возьмите Стража в прицел, дождитесь наведения и нажмите **Q**. Удар проходит через небо и отзывается трещиной в плитах двора.

## Управление

| Действие | Клавиши |
| --- | --- |
| Войти во двор | **Enter** |
| Движение и ускорение | **W A S D** · удерживать **C** |
| Камера и прицел | Мышь или стрелки |
| Взять цель или отпустить | **Tab** |
| Прыжок на земле | **Пробел** · отпустите раньше для низкого прыжка |
| Взлететь или приземлиться | **F** |
| Подъём и снижение в полёте | **Пробел** и **X** |
| Лёгкий удар | **ЛКМ** или **J** |
| Тяжёлое копьё | Удержать и отпустить **ЛКМ** или **J** · сразу **L** |
| Блок и отражение | **ПКМ** или **K** · нажмите перед попаданием для отражения |
| Рывок | **Shift** · без направления герой отступает |
| Лотос в точке прицела | **E** · расходует 45% энергии |
| Завершающий разлом | **Q** после разрушения печати |
| Памятка и пауза | **P** или **Esc** |
| Скрыть интерфейс | **H** |
| Начать заново | **R** |

## Разработчикам

Публичная часть включает логику игры, работу с анимацией, эффекты, настройку камеры и воспроизводимые проверки. Карта, модели, их привязки, волосы, материалы, звук и сторонние исходные ассеты в Git не входят. Для игры используйте [собранное приложение](https://github.com/veniameen/SkyRift/releases/tag/v0.1.0-mac).

На Mac с Python 3 и Xcode Command Line Tools запустите в корне репозитория

```bash
./Tools/check.sh
```

Скрипт проверяет 20 боёв, четыре набора команд и три испорченных повтора. Затем строит геометрию эффектов с тестовым скелетом. Он сверяет контакт и промах, стоп на попадании, паузу и переход к заданному кадру. Обе проверки работают без Unreal Editor.

<details>
<summary>Навигация по коду</summary>

| Область | Файлы |
| --- | --- |
| Состояния дуэли, команды и поведение Стража | [SkyDuel.h](Source/SkyRift/Private/SkyDuel.h) · [SkyRiftMode.cpp](Source/SkyRift/Private/SkyRiftMode.cpp) |
| Движение и анимация | [RiftAnim.cpp](Source/SkyRift/Private/RiftAnim.cpp) · [RiftAnimBody.inl](Source/SkyRift/Private/RiftAnimBody.inl) |
| Разрывы пространства, взлёт и рывок | [RiftFxRend.inl](Source/SkyRift/Private/RiftFxRend.inl) · [RiftFxFlight.inl](Source/SkyRift/Private/RiftFxFlight.inl) |
| Контакты и заклинания | [RiftFxCues.inl](Source/SkyRift/Private/RiftFxCues.inl) · [RiftFxCombat.inl](Source/SkyRift/Private/RiftFxCombat.inl) |
| Игровой повтор и проверки | [Playthrough.h](Tools/Playthrough.h) · [stage_test.cpp](Tools/ue/jobs/vfx/review/stage_test.cpp) |
| Монтаж из записи боя | [film_edit.py](Tools/film_edit.py) |

Сетка рукава генерируется локально из совместимой модели скриптом [pearl_sleeve.py](Tools/cast/pearl_sleeve.py). Без сетки эта деталь отключена.

</details>

Все кадры на этой странице сняты в Unreal. Ролик смонтирован из повтора с фиксированным шагом 30 Гц и без звука. Реальная частота кадров зависит от компьютера и профиля графики.
