# Project Prompt (Full File Tree)

Use this prompt when asking an AI assistant to work on this repository:

```text
You are helping with a C++ Drogon-based chatbot platform. Analyze and modify the codebase carefully.

Requirements:
- Keep changes minimal and focused.
- Preserve existing behavior unless the task explicitly asks for changes.
- When suggesting refactors, explain tradeoffs.
- Provide file-specific changes and test/build steps.

Project file tree (all files in repo, excluding .git internals):
```
```text
- .gitignore
- CMakeLists.txt
- PROJECT_PROMPT.md
+ build
    - CMakeCache.txt
    + CMakeFiles
        + 3.28.3
            - CMakeCXXCompiler.cmake
            - CMakeDetermineCompilerABI_CXX.bin
            - CMakeSystem.cmake
            + CompilerIdCXX
                - CMakeCXXCompilerId.cpp
                - a.out
        - CMakeConfigureLog.yaml
        - CMakeDirectoryInformation.cmake
        - CMakeRuleHashes.txt
        - Makefile.cmake
        - Makefile2
        - TargetDirectories.txt
        + chatbot_platform.dir
            - DependInfo.cmake
            - build.make
            - cmake_clean.cmake
            - compiler_depend.internal
            - compiler_depend.make
            - compiler_depend.ts
            + controllers
                - DynamicRuleController.cc.o
                - DynamicRuleController.cc.o.d
                - RuleWsController.cc.o
                - RuleWsController.cc.o.d
            - depend.make
            + filters
                - DataValidationFilter.cc.o
                - DataValidationFilter.cc.o.d
            - flags.make
            - link.txt
            - main.cc.o
            - main.cc.o.d
            - progress.make
            + views
                - RuleEngine.cc.o
                - RuleEngine.cc.o.d
        - cmake.check_cache
        - progress.marks
    - Makefile
    - chatbot_platform
    - cmake_install.cmake
    + views
        - RuleEngine.cc
        - RuleEngine.h
- chatbot.log
- config.yaml
+ config
    - .config.json.swp
    - config.json
    - rules.json
+ controllers
    - BotController.h
    - DynamicRuleController.cc
    - DynamicRuleController.h
    - RuleWsController.cc
    - RuleWsController.h
+ filters
    - DataValidationFilter.cc
    - DataValidationFilter.h
- main.cc
+ models
    - model.json
+ services
    - .RuleEngine.cc.swp
    - DatabaseService.h
    - QueryProvider.h
+ test
    - CMakeLists.txt
    - test_main.cc
+ views
    - RuleEngine.csp
    + assets
        - rule-engine.css
        - rule-engine.js
```

```text
Task:
[Describe your task here]
```
