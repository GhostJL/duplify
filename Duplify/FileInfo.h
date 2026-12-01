#pragma once

#include <msclr/marshal_cppstd.h>

namespace Duplify {
    public ref struct FileInfo {
        System::String^ FullPath;
        System::String^ Name;
        System::String^ Extension;
        long long Size;
        System::String^ Hash;
        bool IsOriginal;
        bool IsSelected;
        System::DateTime CreationTime;
        System::DateTime LastWriteTime;
    };

    public ref class ScanOptions {
    public:
        ScanOptions() {
            ExtensionFilter = System::String::Empty;
            ExcludedDirectories = gcnew System::Collections::Generic::List<System::String^>();
            MinimumSize = 0;
            MaximumSize = 0;
            HasMinimumSize = false;
            HasMaximumSize = false;
            FollowLinks = false;
            IncludeProtectedDirectories = false;
            BeforeHashForTesting = nullptr;
        }

        System::String^ ExtensionFilter;
        System::Collections::Generic::List<System::String^>^ ExcludedDirectories;
        long long MinimumSize;
        long long MaximumSize;
        bool HasMinimumSize;
        bool HasMaximumSize;
        bool FollowLinks;
        bool IncludeProtectedDirectories;
        System::Action<System::String^>^ BeforeHashForTesting;
    };

    public ref class ScanRequest {
    public:
        ScanRequest(System::String^ rootPath, ScanOptions^ options) {
            RootPath = rootPath;
            Options = options;
        }

        System::String^ RootPath;
        ScanOptions^ Options;
    };

    public ref class SkippedFileInfo {
    public:
        System::String^ Path;
        System::String^ Reason;
    };

    public ref class DuplicateScanResult {
    public:
        DuplicateScanResult() {
            Groups = gcnew System::Collections::Generic::Dictionary<System::String^,
                System::Collections::Generic::List<FileInfo^>^>();
            SkippedItems = gcnew System::Collections::Generic::List<SkippedFileInfo^>();
            SkippedFiles = 0;
            SkippedDirectories = 0;
            SkippedLinkedDirectories = 0;
            FilteredFiles = 0;
        }

        System::Collections::Generic::Dictionary<System::String^,
            System::Collections::Generic::List<FileInfo^>^>^ Groups;
        System::Collections::Generic::List<SkippedFileInfo^>^ SkippedItems;
        int SkippedFiles;
        int SkippedDirectories;
        int SkippedLinkedDirectories;
        int FilteredFiles;
    };
}