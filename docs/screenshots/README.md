# Screenshot provenance

`teacher.png` and `student.png` are lossless PNG conversions of `Classroom-96-1200.bmp` and `Student-96dpi.bmp` from the local `ui_layout` suite on Windows. These are actual Win32 controls rendered by the layout harness with a dummy code, sample state and no paired device. The harness controls DPI and geometry. Desktop themes may differ.

To refresh, follow [the test guide](../../karizmi/TESTING.md), run `ctest --test-dir karizmi/build/release -R ui_layout --output-on-failure`, then inspect `karizmi/build/release/ui-screenshots`. Confirm dimensions and the sample state. Convert the bitmap to PNG without altering its contents. Review for user data before committing. Only use live images with explicit consent and no identifying or licensing data.
