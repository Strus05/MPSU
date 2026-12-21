# Перенос ШИМ из Simulink на STM32G474

Практический конспект для MATLAB/Simulink R2025b и NUCLEO-G474RE. Начинаем с трёхфазной синусоидальной ШИМ (SPWM), генерируем C, проверяем его на ПК в режиме SIL и готовим первый запуск на плате. Упражнения на ПК выполняются без двигателя и силового моста.

## 1. Подготовка

- Для первых упражнений нужны MATLAB, Simulink, Simulink Coder и Embedded Coder. В проверенной установке R2025b оба Coder доступны.
- Для SIL на Windows нужен компилятор. На этом компьютере проверен MinGW-w64 8.1 из папки `C:\mingw81`.
- Для STM32 в R2025b используется **Embedded Coder Support Package for STMicroelectronics STM32 Processors**. В документации начиная с R2026a пакет называется **STM32 Microcontroller Blockset**.
- В проекте уже есть `MATLAB/ain_pwm_demo.slx`. Чтобы повторить упражнение с нуля, создайте **Blank Model** и сохраните его как `ain_pwm_demo.slx` в отдельной рабочей папке.

[Пакет STM32 для R2025b](https://www.mathworks.com/matlabcentral/fileexchange/43093-embedded-coder-support-package-for-stmicroelectronics-stm32-processors) · [Совместимые компиляторы R2025b](https://www.mathworks.com/content/dam/mathworks/mathworks-dot-com/support/sysreq/files/system-requirements-release-2025b-supported-compilers.pdf)

## 2. Учебная схема в Simulink

1. Добавьте два блока **Constant**. Первый назовите `fHz` со значением `50`, второй — `m` со значением `0.6`. Это частота выходного напряжения в герцах и коэффициент модуляции. Частота несущей ШИМ в примере — 5 кГц.
2. Добавьте **MATLAB Function**, откройте его и вставьте код.

~~~matlab
function [dA, dB, dC] = pwm_duty(fHz, m)
%#codegen
persistent theta
if isempty(theta)
    theta = 0;
end

Ts = 0.0002;

dA = 0.5 + 0.5 * m * sin(theta);
dB = 0.5 + 0.5 * m * sin(theta - 2*pi/3);
dC = 0.5 + 0.5 * m * sin(theta + 2*pi/3);

theta = mod(theta + 2*pi*fHz*Ts, 2*pi);
end
~~~

3. Соедините константы с соответствующими входами функции. Подайте `dA`, `dB` и `dC` на **Scope** с тремя входами. Если вход один, поставьте **Mux** с тремя входами.
4. Добавьте три блока **Out1** из **Simulink → Sinks**. Именно `Out1` стоит искать в интерфейсе. Тип блока в документации называется **Outport**. Переименуйте блоки в `dA`, `dB`, `dC` и подключите их ответвлениями от линий, идущих к Scope. Scope показывает внутренние сигналы. Out1 задаёт внешний выход модели, видимый в интерфейсе C-кода.

[Блок MATLAB Function](https://www.mathworks.com/help/simulink/slref/matlabfunction.html) · [Блок выходного порта](https://www.mathworks.com/help/simulink/slref/outport.html)

## 3. Шаг контроллера и шаг решателя

1. Выберите **MATLAB Function → Simulation → Property Inspector**. Задайте **Update method = Discrete** и **Sample time = 0.0002**. Это период вызова функции, 200 мкс.
2. Откройте **Ctrl+E → Solver**. Задайте **Type = Fixed-step**, **Solver = discrete (no continuous states)** и **Fixed-step size = 0.0002**. В поле **Stop Time** модели поставьте `0.06`.
3. Нажмите **Run**. В Scope ожидаются три кривые со сдвигом 120 градусов и уровнями около 0,2–0,8. При 50 Гц за 60 мс видны три периода. При `Stop Time = 0.04` их будет два той же ширины. При `m = 0` все три сигнала равны `0.5`. После проверки верните `m = 0.6`.

**Почему при изменении Stop Time график растягивался.** Внутри функции `Ts` задаёт приращение фазы за один вызов. Период вызова задаётся в Simulink. При автоматическом шаге и отсутствии явного дискретного периода Simulink может разбить весь прогон примерно на 50 шагов. Поэтому при смене Stop Time с 1 с на 5 с рисунок растягивается по времени. В нашей схеме `Ts` и `Sample time` должны совпадать.

**Где применять Variable-step.** В полной модели с двигателем и мостом можно использовать Variable-step, оставляя регулятор дискретным. Решатель рассчитывает непрерывную часть между тактами регулятора. Для отдельной модели под генерацию C через `ert.tlc` используется Fixed-step.

[Правила выбора шага Simulink](https://www.mathworks.com/help/simulink/ug/fixed-step-solvers-in-simulink.html)

## 4. Генерация и чтение C-кода

1. Откройте **Ctrl+E → Code Generation → System target file**. Выберите первую строку **ert.tlc — Embedded Coder**. Вторая строка с таким же именем предназначена для проекта Visual C/C++. Поле **Shared coder dictionary** оставьте пустым.
2. Включите **Generate code only** и сохраните модель. В MATLAB откройте её папку как **Current Folder** и выполните:

~~~matlab
slbuild('ain_pwm_demo')
~~~

3. Откройте `ain_pwm_demo_ert_rtw/ain_pwm_demo.c` и `ain_pwm_demo_ert_rtw/ain_pwm_demo.h`. `ain_pwm_demo_step()` выполняет один такт. `ain_pwm_demo_initialize()` вызывается один раз при запуске. Глобальная структура `ain_pwm_demo_Y` содержит `dA`, `dB`, `dC`.
4. В проверенном C множитель `0.3` равен половине `m`, а угол увеличивается на `0.06283185` рад за такт. Первая тройка при нулевом угле — примерно `0.5000`, `0.2402`, `0.7598`. Сто вызовов образуют период 20 мс. В заголовке стоит `Intel->x86-64 (Windows64)`. Для STM32 код будет собран заново из копии модели с другой аппаратной целью.

**Ошибка «cannot be used with a variable-step solver».** Верните Fixed-step и дискретный решатель. Сообщение о пропавшем `.slxc` при первой сборке само по себе штатное. Настройки можно восстановить командой:

~~~matlab
mdl = 'ain_pwm_demo';
load_system(mdl);
set_param(mdl, 'SolverType', 'Fixed-step');
set_param(mdl, 'Solver', 'FixedStepDiscrete');
set_param(mdl, 'FixedStep', '0.0002');
set_param(mdl, 'GenCodeOnly', 'on');
save_system(mdl);
slbuild(mdl);
~~~

[Подготовка модели к генерации C](https://www.mathworks.com/help/ecoder/ug/standard-methods-to-prepare-a-model-for-code-generation.html) · [Команда slbuild](https://www.mathworks.com/help/simulink/slref/slbuild.html)

## 5. SIL на ПК и ошибка обнаружения MinGW

SIL (Software-in-the-Loop) запускает скомпилированный C на ПК. По трём выходам его можно сравнить с обычной симуляцией. Таймер STM32 в SIL не моделируется. Proteus VSM и Wokwi поддерживают некоторые другие STM32, а поддержка STM32G474 в их опубликованных списках не подтверждена. Выводы и защиты G474 проверяем на реальной Nucleo.

Если MinGW ещё не установлен, установите пакет поддержки MinGW через **Add-Ons**. При существующей установке сохраните работу, закройте MATLAB и выполните в **PowerShell**:

~~~powershell
$env:MW_MINGW64_LOC = 'C:\mingw81'
& 'C:\Program Files\MATLAB\R2025b\bin\matlab.exe'
~~~

На этом компьютере после `setenv` внутри открытого MATLAB команда `mex -setup` видела компилятор, а SIL всё равно выдавал **No supported compiler detected**. Проверенный способ — передать переменную окружения до запуска нового процесса MATLAB. На временной копии модели после этого прошли проверка MEX и весь SIL. Simulink выбрал **MinGW64 | gmake (64-bit Windows)**.

1. Для проверки настройки компилятора выполните `mex -setup C` и `mex -setup C++`. Ожидается сообщение о выборе **MinGW64 Compiler**.
2. Откройте модель. Оставьте Fixed-step `0.0002` и Stop Time `0.06`. Снимите **Generate code only** для компиляции.
3. В **Apps → SIL/PIL Manager** выберите **System Under Test = Top model**, **Software-in-the-Loop (SIL)** и **Automated Verification**.
4. Выделите линии `dA`, `dB`, `dC`. В **Monitor Signals** включите **Log Selected Signals** и **Make Selected Signals Testpoints**.
5. Нажмите **Run Verification → Compare Runs**. Сравните три выхода обычной симуляции и SIL на одинаковых входах. Ожидаются одинаковые начальные значения, диапазоны и периоды.

**Результат сравнения.** При нулевых допусках Simulation Data Inspector показал шесть Mismatch. В журнал попали три внешних выхода и те же три сигнала внутри модели. У всех строк максимальная разница составила `1.11e-16` при типе `double` и одинаковом периоде `0.0002`. Такой порядок разницы соответствует округлению чисел с плавающей точкой. В **Compare → Options** задайте общий **Absolute Tolerance = 1e-12**, оставьте **Relative Tolerance = 0** и **Time Tolerance = 0**, затем повторите **Compare**. При таком допуске все шесть строк должны дать Match. Критерий относится к данной учебной модели с безразмерными выходами от 0 до 1. [Допуски Simulation Data Inspector](https://www.mathworks.com/help/simulink/ug/how-the-simulation-data-inspector-tool-compares-time-series-data.html)

Для запуска только SIL из командного окна MATLAB:

~~~matlab
out = sim('ain_pwm_demo', ...
    'SimulationMode', 'software-in-the-loop (sil)', ...
    'StopTime', '0.06');
~~~

[Установка MinGW](https://www.mathworks.com/help/matlab/matlab_external/install-mingw-support-package.html) · [SIL/PIL Manager](https://www.mathworks.com/help/ecoder/ug/verification-workflow-with-silpil-manager.html) · [Устройства Proteus Cortex-M4](https://www.labcenter.com/documents/?327=) · [Устройства Wokwi](https://docs.wokwi.com/getting-started/supported-hardware)

## 6. Подготовить прошивку для NUCLEO-G474RE

Сборка прошивки и измерения на Nucleo пока не подтверждены. Ниже порядок первого запуска.

1. Сохраните копию модели как `ain_pwm_stm32.slx`. Установите пакет поддержки STM32 из раздела 1. Для R2025b MathWorks указывает STM32CubeMX 6.12.0, STM32CubeProgrammer 2.17.0 и проверенный GNU Arm 13.2.1.
2. В **Ctrl+E → Hardware Implementation** выберите **STM32G4xx Based**. В CubeMX создайте проект для **NUCLEO-G474RE** и настройте **TIM1 Channel 1** на ШИМ 5 кГц. Сохраните `.ioc` и укажите его в ресурсах оборудования модели.
3. Добавьте **PWM Output**, привязанный к TIM1 и каналу 1. Подайте константу `50`. Блок принимает заполнение в процентах. Снимите **Generate code only**, подключите Nucleo по USB через ST-LINK и нажмите **Build, Deploy & Start**.
4. Измерьте сигнал на выводе, назначенном в CubeMX. При 5 кГц период составит 200 мкс. При 50% импульс длится 100 мкс, при 25% — 50 мкс. Затем подайте вместо константы `dA` через **Gain = 100**. Импульс должен меняться примерно от 40 до 160 мкс с периодом 20 мс.
5. Добавьте `dB` и `dC` на каналы 2 и 3. Настройте комплементарные выходы, аппаратное мёртвое время и **Break**. Проверьте полярность, частоту, мёртвое время и выключение выходов тестовым сигналом Break на Nucleo до подключения моста.
6. Для следующего опыта используйте мост на 24 В, источник с ограничением тока и резистивную или RL-нагрузку. Эта сборка нужна для проверки ШИМ и измерений. Рабочий режим двигателя 5АИ56А4 в треугольнике требует отдельной силовой части на 220 В между фазами.

[Таблица инструментов для STM32](https://www.mathworks.com/help/stm32b/gs/supported-stm32-boards.html) · [Пример PWM Output](https://www.mathworks.com/help/stm32b/ug/PWM-Example.html)

## 7. Применить к существующему АИН

В проверенном примере `Computer_simulation/lr3_AIN.slx` три блока **Relational Operator** сравнивают задания фаз с треугольной несущей `treugol` от −1 до +1. Частота несущей — 450 Гц. Возьмите три нормированных задания перед компараторами и вычислите `duty = (1 + s)/2` для каждого. В симуляции остаются мост, компараторы, блоки задержек и измерители. На плате фронты и задержки формирует аппаратный таймер.

Сначала сравните исходную SPWM и дискретную версию при одинаковой частоте 450 Гц. Для одного расчёта за период задайте `Ts = 1/450` в алгоритме и тот же период блоку. Сопоставляйте заполнение по периодам и порядок фаз с учётом момента выборки. После сверки перейдите на 5 кГц с периодом `0.0002`. SVPWM добавляется вторым режимом с теми же тремя выходами.
