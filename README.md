# MCWZXing – Aztec Code Encoder (Omnis Studio xComp)

MCWZXing is an **Omnis Studio external component (xComp)** that provides functions to encode text into **Aztec Codes**, outputting images in **PNG and SVG formats** using the **ZXing-C++ library**.


## Features

- Encode text into **Aztec Code**
- Output formats:
  - PNG (in-memory or file)
  - SVG (in-memory or file)
- Configurable:
  - Image width & height
  - Margin size
  - Error correction level
- Retrieve last error message


## Requirements

- **Omnis Studio**
- **Visual Studio 2022**
- **vcpkg package manager**
- ZXing-C++ library via vcpkg:

```bash
vcpkg install zxing-cpp:x64-windows-static
```


## Acknowledgements

- ZXing-C++: https://github.com/zxing-cpp/zxing-cpp
- Microsoft vcpkg
- Omnis Studio: www.omnis.net
