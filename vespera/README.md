# VesperaOS Port Layer for OpenJDK 8

This directory holds VesperaOS-specific files kept separate from upstream `jdk8u/`:
- Static JNI dispatch table (`JNI_OnLoad_*` per JEP 178)
- Minimal compatibility shims/overrides for `vesplib` where needed during bringup
