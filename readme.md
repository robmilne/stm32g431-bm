# stm32g431-bm
Example of a bare metal, non-preemptive operating system.  User configurable preprocessor macros allow the user to experiment with program features and code size.  The profusion of conditional preprocessor build macros can be removed for derived projects.

The project is configurable to use OS-like tasks or simple time comparison loops according to the user's preference.  Either method permits non-blocking process concurrency when state logic is used.  Task create, start, stop, and delete methods are similar to typical RTOS task methods, whereas raw timer comparison loops are manual and require slightly less memory.

The project is configurable to use an interactive menu that interfaces with UART terminal software like Tera Term, minicom, etc. to execute test functions.  The menu feature is useful for developing unit tests.

The project was built for the MB1367C Nucleo64 board (UM2505).  Similar Nucleo boards can use this project with minor adjustments in STM32CubeMX.  The *main* branch of the GIT repository is for the Eclipse-based STM32CubeIDE environment.  The *cmake* branch is for the Visual Studio Code environment with STM32 extensions.

---
## Environment
STM32CubeMX v6.16.1
### STM32CubeIDE (main branch)
- v2.0.0
### Visual Studio Code STM32CubeIDE Extension (cmake branch)
- v3.7.0
---
## STM32CubeMX setup
- General purpose timer with a 1 KHz frequency is used as the clock source for the timer.c file (TIM17).
- GPIO output pin for LED blinking (PA5)
- GPIO input pin for asynchronous input events (PC13).  The input pin is configured as an interrupt.
- Two UART peripherals are instantiated, but only one can be enabled by source code depending on whether the user wishes to use the USB Virtual COM Port of the on-board ST-Link (LPUART1) or the Arduino TX/RX pins (USART1).  The UARTS are configured with a 115000 baud rate, N81 parity/length/stop and interrupt enabled.

![MX GPIO](./images/mx-gpio.png)

All drivers are configured as LL (low level) in the *Advance Settings* of the *Project Manager* tab to minimize code size.

![MX Project Manager](./images/mx-prj_manager.png)

The minimun heap size in *Project Manager -> Project -> Linker Settings* is set to zero.  The minimum stack size can also be set to zero, though doing so will causes MX to pop up a warning.  The available stack size for the MCU is all the RAM not allocated by the project (*.bss*).  A non-zero minimum stack size value instructs the linker to allocate an unused RAM space at the end of the *.bss* region.  This prevents the project from declaring so many variables that no memory is left for a stack of the minimum size.  It is a kind of insurance policy against over allocation of RAM.  Actual stack space is measured by subtracting the *_estack* value in the linker file from the *__bss_end* value in the map, which for this project is around 30K.  If the default 0x400 size is used as the minimum stack size, the build report will show an additional 1024 bytes added to the RAM which is not an accurate measure of RAM used by the project.  The stack can grow down into this space without issue.  Only when the stack grows past the actual end of the *.bss* do exceptions occur (see the recursion test below).

---
## User Configuration
The project is manually configured with preprocessor defines in the user "Private defines" section of the *Core/main.h* file.  The build size of the project varies from 64 bytes RAM and 6 KB Flash to 1.6 KB RAM and 38.7 KB Flash.  Enabling the UART terminal with *stdio.h* floating point support increases the build size significantly.

### Timer Configuration
- **#define TIMER_TYPE_TASK 1** => the timer driver uses OS-like tasks which are scheduled/executed by calls to the *taskProc()* function.
  - **MAX_TIMER_TASKS** => Defines the maximum number of tasks that are allocated at compile time.  An assert will result if the program creates more tasks than this value.
- **#define TIMER_TYPE_TASK 0** => the timer driver uses *timerStamp()* and *timerElapsed()* functions in a loop to determine when a period of time has elapsed.

### UART Configuration
Program size mostly depends on the presence of the UART and associated menuing/test source files.

- **#define TERMINAL_ENABLE 1** => A UART driver is enabled and a menu interface connects to terminal software.
  - **CMD_UART = 1** => *LPUART1* UART driver is active (ST-Link Virtual COM Port).  Note that if this option is selected, UART communication will work only if the Nucleo board has the power selector jumper set to *5V_STLK*.
  - **CMD_UART = 2** => *USART1* UART driver is active (Arduino TX/RX pins).
  - **PRINT_FLOAT_ENABLE** enables/disables a floating point terminal test.  The test uses significant memory resources.  If **STDIO_ENABLE** is set to **1**, the project build settings have to be altered as per the **float** test description below.
  - **RECURSION_ENABLE** enables/disables the recursion terminal test.  Multiple recursive executions via the terminal will cause the MCU to run out of memory, causing a hard fault.  Debugger inspection of the call stack and stack pointer during this process is helpful in understanding stack behaviour.  Recursion is **NOT** recommended for use in embedded systems and is presented here only as a demonstration of stack overflow.
  - **STDIO_ENABLE = 1** => UART input/output uses the *stdio.h* library.  Use of *stdio.h* functions can increase code size dramatically.
  - **STDIO_ENABLE = 0** => UART input/output uses local *iofunc.c* functions that require less code space and are reentrant.

- **#define TERMINAL_ENABLE 0** => No UART is enabled and terminal test sources are not built.  User interaction is limited to the *USER_BUTTON* GPIO input pin.

---
## Interrupts
STM32CubeMX generates the default interrupt handlers in the *stm32g4xx_it.c* file.  Each handler has a callback function to application code placed in a "USER CODE ..." section.  Callbacks are executed within the interrupt context and must return quickly to minimize latency.

 - **GPIO_EXTI Interrupt**<br />
The *blinkBtnCallback()* function is a state machine that controls the blink state.  *USER_BUTTON* events set the LED blink rate at 1 Hz, 2 Hz or to stop blinking.

 - **General Purpose Timer Interrupt**<br />
The *timerISRCallback()* routine increments the *timer_tick* variable.  If **TIMER_TYPE_TASK** is set to **1** in *main.h*, the handler compares the *timer_tick* value with the timer *stop_time* variable of each task that is in the waiting state.   If *timer_tick* is equal or greater than *stop_time*, the timer state is changed to ready.  Execution of the task function happens in *taskProc()* rather than in the handler.

 - **LPUART1 OR USART1 Interrupt**<br />
The *uartISRCallback()* function reads the UART ISR register to determine if the interrupt is a RXNE (Read Data Register Not Empty), TXE (TX Data Register Empty) or a combination of error flags.  If the RXNE bit is set, the handler copies the byte in the UART RDR register to the RX ring buffer if it has space to accommodate the byte.  If the TXE bit is set, The handler checks if the TX ring buffer has any data, and if so, it copies the data to the UART TDR register.  The handler disables the TX interrupt when the TX ring buffer is empty.

---
## Tasks or Loops
Tasks/loops must not block while waiting for asynchronous events. Real-time performance and concurrency are possible by using state logic to promptly exit the task/loop until a state change occurs as a result of interrupt handling or other task/loop process.  Lengthy processes should be broken into state phases to permit the servicing of other processes.  The *blink.c* example shows how waiting for an asynchronous *USER_BUTTON* interrupt does not affect the operation of other tasks/loops.

Tasks are enabled if **TIMER_TYPE_TASK** is configured to **1** in *main.h*.  Tasks are scheduled and executed by the *taskProc()* function.  *taskProc()* must be frequently called to maintain real-time performance, and indeed, the main loop consists of one line of code, which is the call to *taskProc()*.

- **blinkTask**<br />
*blinkTask()* is a cyclic task created by *blinkTaskInit()*.  The task simply toggles the LED GPIO pin when executed by *taskProc()*.  The period of *blinkTask()* is controlled by the state machine in *blinkBtnCallback()*.

- **cmdProc**<br />
If **TERMINAL_ENABLE** is configured to **1**,  a cyclic task *cmdProc()* is created by *cmdTaskInit()*.  This task reads the UART RX buffer for terminal input and uses the C *strtok()* library function to extract function tag and argument strings.  *cmdProc()* compares the tag string to the each tag in the *cmds* array until a match is found.  If there is a match, the function associated with the tag is called with the argument string as the parameter.  For menu test functions that create tasks, the user **MAX_TIMER_TASKS** configuration setting determines the number of tasks can be safely created or recursively nested.  If task creation excedes the **MAX_TIMER_TASKS** limit an error message is printed before entering the *Error_Handler()* trap.<br /><br />
*taskProc()* and *cmdProc()* are designed to be reentrant such that functions called by *cmdProc()* are free to recursively reenter *taskProc()* to reenter *cmdProc()* to call other functions via the terminal.  In these cases, it is recommended that the stack register be monitored to prevent exceptions.

- **cmdDelayTask**<br />
If **TIMER_TYPE_TASK** is configured to **1**, a one-shot task *cmdDelayTask()* is created by *cmdTaskInit()*.  The *cmdDelay()* function activates the one-shot task, sets the task period and waits for the flag in a blocking loop.

If **TIMER_TYPE_TASK** is configured to **0**, tasks are disabled and delay timing is implemented with loops using *timerStamp()/timerElapsed()* functions.

---
## Test Menu
Test functions are enabled when the **TERMINAL_ENABLE** define is set to **1** in *main.h*.  A set of test functions that appear in the UART terminal menu are enabled/disabled by user defines inside the *tests.h* file.  It is easy to extend this arrangement to other functions and other files containing functions by adding tests to the *cmds* array in *cmd.c*.

A test function is executed when the user hits the enter key after typing the test tag, plus a space separated argument if it is required (arg prompt indicates range in angle brackets).  Tests print 'ok' or 'fail' when they return.

![MENU](./images/menu.png)

- **reset**<br />
The **reset** test is a unit test of the NVIC_SystemReset() function.  The test runs the *cmdDelay()* function with a user specified timeout prior to resetting the MCU.  The function takes no parameter.<br /><br />
If **TIMER_TYPE_TASK** is defined as **1**, *cmdDelay()* starts the *cmdDelayTask()* one-shot task, and then runs a *taskProc* loop that waits until the one-shot task executes.  When the flag is cleared by the one-shot task, the loop ends and the MCU is reset.<br /><br />
If **TIMER_TYPE_TASK** is defined as **0**, *cmdDelay()* runs the blocking *timerDelay()* function.  When the delay is finished, the MCU is reset.

- **float**<br />
The **float** test is a unit test for floating point io.  The test takes a float string parameter and converts the string to a binary value before printing the converted float and integer values to the terminal.  The function returns false if the parameter is not a valid float string.<br /><br />
  ![FLOAT](./images/float.png)<br />
Note that if the user sets **STDIO_ENABLE** to **1**, the build settings need to be adjusted to allow float printf/scanf because the project uses the nano runtime library.  This significantly increases the code size of the project.<br />
In cmake (cmake branch), using *stdio.h* requires appending the following line to the linker flags section of the cmake/gcc-arm-none-eabi.cmake file:<br />
  - ```
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -u _printf_float -u _scanf_float")
    ```
  In STM32CubeIde (main branch):<br />
  ![IDE_BUILD](./images/cubeide_build.png)

- **led**<br />
The **led** test is not a unit test, but rather a main loop example.  The test requires a user supplied argument ranging from 1 to 10000 milliseconds as the LED blink period for the task/loop.  The function runs a blocking main-like loop until a keyboard key is pressed.<br /><br />
If **TIMER_TYPE_TASK** is defined as **1**, a task is created to toggle the LED at the user specified period.  The test loop executes *taskProc()* in the same way as the main loop.  When a the keyboard event arrives, the test task is deleted before exiting the loop.  LED toggling is affected by both the task created by the test and the USER_BUTTON controlled *blinkTask()* created in *main.c*.  Note that the *cmdProc()* task is inactive and the *blinkTask()* task is active during the test loop.<br /><br />
If **TIMER_TYPE_TASK** is defined as **0**, the test loop uses a local *app_timer_t* timer routine to toggle the LED until the arrival of a keyboard event.  The test loop calls *blinkProc()* to keep the button controlled blink loop running.<br /><br />
The following oscilloscope capture shows the state of the LED pin when a 1 millisecond arg is given:<br />
![LED SCOPE](./images/DS2_202612724044.png)

- **load**<br />
The **load** test is not a unit test, but rather a main loop example.  The test requires a user supplied argument ranging from 1 to 100.  The test parameter sets the number of LED blink tasks/loops to create.  The blink period is increased slightly with each succesive task/loop so that the LED behaves erratically.  The function runs a blocking main-like loop until a keyboard key is pressed.<br /><br />
If **TIMER_TYPE_TASK** is defined as **1**, the test creates the requested number of tasks to toggle the LED.  The test loop executes *taskProc()* in the same way as the main loop.   If more tasks are created than permitted by the **MAX_TIMER_TASKS** define, the program will print an assert message before calling the Error_Handler() function.  When a keyboard event arrives, the test tasks are deleted.  Note that the *cmdProc()* task is inactive and the *blinkTask()* task is active during the test loop.<br /><br />
If **TIMER_TYPE_TASK** is defined as **0**, the test loop uses local *app_timer_t* timers to toggle the LED until the arrival of a keyboard event.  The test loop calls *blinkProc()* to keep the button controlled blink loop running.<br /><br />

- **recur**<br />
If **RECURSION_ENABLE** is configured as **1**, the **recur** test is compiled.  The test function takes no parameter.  Each execution of this test function prints the depth of nesting and prompts the user for the exit character.  The function runs a blocking main-like loop to run the task/loop processes, including *cmdProc()*.  The main difference between this test and the *led* and *load* tests is the use of a 'peek' function in the UART drivers which permits a keyboard escape character without disturbing the RX queue.  Since the menuing system stays active, the user can use the terminal to repeat another call to *recur*, or any other menu function.  When the '!' key is detected, the stack unwinds and the 'ok' message is displayed by the return of each nested *recur*.  Since *recur* allocates a 2K local buffer on the stack, repeated calls of *recur* will rapidly decrease the stack pointer address (ARM stack grows down) until it intrudes into the variable region of RAM and causes a hard fault exception.  For the STM32G431, the available stack size is around 30K, and therefore ~15 recursions will break the system.  It is instructive to set a debugger breakpoint to inspect the SP register and call stack with each additional call to *recur*.  The following screenshot shows three successive calls to *recur* followed by the '!' key stroke.<br />
![RECUR](./images/recur.png)

---
## Cppcheck (cmake branch)
The cmake CMAKE_EXPORT_COMPILE_COMMANDS option is enabled in the base *CMakeLists.txt* file to help cppcheck to find include paths during code checking.  The generated *compile_commands.json* file is located in the build/Debug directory.

Example linux terminal command to run cppcheck from the root of the project:

    cppcheck --enable=all --inconclusive --std=c11 --enable=style --project=./build/Debug/compile_commands.json --checkers-report=cppcheck_report.txt
