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

    public ref class DuplicateScanResult {
    public:
        DuplicateScanResult() {
            Groups = gcnew System::Collections::Generic::Dictionary<System::String^,
                System::Collections::Generic::List<FileInfo^>^>();
            SkippedFiles = 0;
            SkippedDirectories = 0;
            SkippedLinkedDirectories = 0;
        }

        System::Collections::Generic::Dictionary<System::String^,
            System::Collections::Generic::List<FileInfo^>^>^ Groups;
        int SkippedFiles;
        int SkippedDirectories;
        int SkippedLinkedDirectories;
    };
}