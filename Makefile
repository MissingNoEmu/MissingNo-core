.PHONY: format

.DEFAULT:
	$(error Unknown target '$@'. Use 'make format')

format:
	@find . -type f -name '*.c' -print0 | xargs -0 clang-format -i