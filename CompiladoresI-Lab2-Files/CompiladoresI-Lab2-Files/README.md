# Evaluación Lab 2 — Proyecto de trabajo

Completa únicamente `src/Conditional.cpp`, `src/Parallel.cpp` y `src/Continue.cpp`.
Las interfaces y los campos del AST están en `src/Workspace.hpp`.
`src/Core.cpp` contiene el parser suministrado y `src/Engine.cpp`, el análisis y la ejecución de base.
Las pruebas usan fragmentos del subconjunto de MiniLang, no requieren un programa principal en MiniLang.

En `/work`, usa `make check` o filtra por tarea con `make check BLOCK=ast`,
`make check BLOCK=sem` o `make check BLOCK=runtime`. Las muestras comparten un ejecutable:
si no compila, corrige primero el error de C++. Un diagnóstico `TODO` indica código pendiente.
