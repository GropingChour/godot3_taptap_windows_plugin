#ifndef MINIZ_EXPORT_H
#define MINIZ_EXPORT_H

#ifdef _WIN32
  #if defined(MINIZ_DLL)
    #if defined(MINIZ_EXPORTS)
      #define MINIZ_EXPORT __declspec(dllexport)
    #else
      #define MINIZ_EXPORT __declspec(dllimport)
    #endif
  #else
    #define MINIZ_EXPORT
  #endif
#else
  #define MINIZ_EXPORT
#endif

#endif /* MINIZ_EXPORT_H */
