# MIDI Zine


# Build


```bash
mkdir -p build
cmake -B./build -DPICO_BOARD=pico2_w -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
```

If you are using *clangd* then:

```bash
cp ./build/compile_commands.json .
```
