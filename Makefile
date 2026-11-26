.PHONY: format

.DEFAULT:
	$(error Unknown target '$@'. Use 'make format')

format:
	@find . -type f \( -name '*.c' -o -name '*.h' \) -print0 | xargs -0 clang-format -i