# C Smart Pointer Collection

This is a C library which contains implementations of various smart pointers

## About

This library aims to provide clean and simple implementations of various smart pointers
and other memory-related utility classes inspired by types provided by C++

## Build

Run the following to build the library files

```
make lib
```

This will create two library files in `build/lib`:

- a static `libcspc.a` library
- a shared `libcspc.so` library

The public include headers can be found in `include/`

## Testing

Run the following to run tests

```
make test
```

*The tests right now are pretty bare-bones and basic. Up for improvement`