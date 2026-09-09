default:
	@echo "Specify a target. Options: debug, release"

analysis:
	cmake --preset linux-analysis; cmake --build --clean-first --preset linux-analysis 2>&1 | tee build/linux-analysis/build.log

clean:
	@rm -rf build/
