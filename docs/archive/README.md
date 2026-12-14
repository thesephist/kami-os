# Camera development archive

These records cover the separate Camera and Cine apps before upstream unified them. They preserve earlier design decisions, experiments, and device measurements. For the current implementation, see [still photo capture](../capture-performance.md) and [local development](../../CONTRIBUTING.md#local-fork-development).

- [Camera comparison and implementation review](cine-camera-review.md) covers sensor settings, memory ownership, and the introduction of EXIF.
- [Shutter input study](cine-camera-input.md) compares preview polling gaps on the earlier hardware builds.
- [Design sheet notes](cine-camera-design-review.md) describe the retired viewer and the limits of its color emulation. Commit `3647768` retains the source and tests for historical reproduction.
- [Device validation log](cine-camera-validation.md) records each experiment against its own build. Local captures and firmware backups are private.
