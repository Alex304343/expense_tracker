.PHONY: run-release run-debug run-test-release run-test-debug build-release build-debug build-test-release build-test-debug clean help windows-release-build

help:
	@cmake -E echo "Доступные команды:"
	@cmake -E echo "  make build-debug           - Сборка приложения (Debug)"
	@cmake -E echo "  make build-release         - Сборка приложения (Release)"
	@cmake -E echo "  make run-debug             - Сборка и запуск приложения (Debug)"
	@cmake -E echo "  make run-release           - Сборка и запуск приложения (Release)"
	@cmake -E echo "  make build-test-debug      - Сборка тестов (Debug)"
	@cmake -E echo "  make build-test-release    - Сборка тестов (Release)"
	@cmake -E echo "  make run-test-debug        - Сборка и запуск тестов (Debug)"
	@cmake -E echo "  make run-test-release      - Сборка и запуск тестов (Release)"
	@cmake -E echo "  make windows-release-build - Сборка приложения под Windows (Release)"
	@cmake -E echo "  make clean                 - Удаление папки build"

clean:
	cmake -E rm -rf build

build-test-debug:
	cmake --preset test-debug
	cmake --build --preset test-debug --target tests -j

build-test-release:
	cmake --preset test-release
	cmake --build --preset test-release --target tests -j

build-debug:
	cmake --preset debug
	cmake --build --preset debug --target app -j

build-release:
	cmake --preset release
	cmake --build --preset release --target app -j

run-test-debug: build-test-debug
	ctest --preset test-debug

run-test-release: build-test-release
	ctest --preset test-release

run-debug: build-debug
	./build/debug/src/app

run-release: build-release
	./build/release/src/app

windows-release-build:
	cmake --preset release
	cmake --build --preset release --config Release --target app -j
