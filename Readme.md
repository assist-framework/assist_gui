### Sperry Tools

#### Troubleshooting

In order for the package to find the SOFA installation is important to:

1 - Declare a SOFA_ROOT environment variable that points to the SOFA installation. For example:
```(bash)
export SOFA_ROOT=$HOME/dev/build/install
```

2 -  Export SOFA's dynamic libraries:
```(bash)
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:${SOFA_ROOT}/lib
```