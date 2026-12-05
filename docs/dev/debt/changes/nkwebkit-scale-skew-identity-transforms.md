# libSceNKWebKit

## add Functional

- [Skew, Scale and Identity TransformOperation and TransformationMatrix::scale3d](../../../core/libs/prx/libSceNKWebKit/src/ScaleSkewIdentityTransformOperations.cpp) (libSceNKWebKit) - not compared with a console module and no title was seen calling them. They follow the pinned [Skew](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/graphics/transforms/SkewTransformOperation.cpp), [Scale](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/graphics/transforms/ScaleTransformOperation.cpp) and [TransformOperation.cpp](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/graphics/transforms/TransformOperation.cpp). The exported `blend` takes a `double` progress, not the pinned `BlendingContext`, so it always uses the replace composite operation.

## remove | `_ZN7WebCore26IdentityTransformOperation6createEv` | `xPYPMODatn4` |
