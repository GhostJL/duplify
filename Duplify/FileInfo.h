#pragma once

#include <msclr/marshal_cppstd.h>

namespace Duplify {  // ← Poner FileInfo en el MISMO namespace
    public ref struct FileInfo {
        System::String^ FullPath;
        System::String^ Name;
        System::String^ Extension;
        long long Size;
        System::String^ Hash;
        bool IsOriginal;
        System::DateTime CreationTime;
        System::DateTime LastWriteTime;
    };
}