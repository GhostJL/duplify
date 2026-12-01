#include "ScannerTests.h"
#include "MainWindow.h"

using namespace System;
using namespace System::IO;
using namespace System::Collections::Generic;
using namespace System::Runtime::InteropServices;
using namespace Duplify;

ref class TestMutationHook {
public:
	String^ TargetPath;
	bool HasChanged;

	TestMutationHook(String^ targetPath) {
		TargetPath = targetPath;
		HasChanged = false;
	}

	void ChangeTarget(String^ path) {
		if (HasChanged || !String::Equals(path, TargetPath, StringComparison::OrdinalIgnoreCase)) return;
		File::WriteAllBytes(TargetPath, gcnew array<Byte> { 1, 3, 5, 7, 9, 11, 13, 15, 17 });
		HasChanged = true;
	}
};

ref class TestNativeMethods abstract sealed {
public:
	[DllImport("kernel32.dll", EntryPoint = "CreateSymbolicLinkW", CharSet = CharSet::Unicode, SetLastError = true)]
	static bool CreateSymbolicLink(String^ linkPath, String^ targetPath, unsigned int flags);
};

static void AssertTest(bool condition, String^ message) {
	if (!condition) throw gcnew InvalidOperationException(message);
}

static String^ NewTestDirectory(String^ name) {
	String^ path = Path::Combine(Environment::GetEnvironmentVariable("TEMP"), "Duplify-" + name + "-" + Guid::NewGuid().ToString("N"));
	Directory::CreateDirectory(path);
	return path;
}

static bool HasSkippedPath(DuplicateScanResult^ result, String^ path, String^ reasonFragment) {
	for each (SkippedFileInfo ^ item in result->SkippedItems) {
		if (String::Equals(item->Path, path, StringComparison::OrdinalIgnoreCase) &&
			item->Reason->IndexOf(reasonFragment, StringComparison::OrdinalIgnoreCase) >= 0) return true;
	}
	return false;
}

static Duplify::FileInfo^ FindFile(DuplicateScanResult^ result, String^ path) {
	for each (KeyValuePair<String^, List<Duplify::FileInfo^>^> ^ group in result->Groups) {
		for each (Duplify::FileInfo ^ file in group->Value) {
			if (String::Equals(file->FullPath, path, StringComparison::OrdinalIgnoreCase)) return file;
		}
	}
	return nullptr;
}

static bool HasDuplicatePair(DuplicateScanResult^ result, String^ firstPath, String^ secondPath) {
	for each (KeyValuePair<String^, List<Duplify::FileInfo^>^> ^ group in result->Groups) {
		bool hasFirst = false;
		bool hasSecond = false;
		for each (Duplify::FileInfo ^ file in group->Value) {
			if (String::Equals(file->FullPath, firstPath, StringComparison::OrdinalIgnoreCase)) hasFirst = true;
			if (String::Equals(file->FullPath, secondPath, StringComparison::OrdinalIgnoreCase)) hasSecond = true;
		}
		if (hasFirst && hasSecond) return true;
	}
	return false;
}

static void TestIdenticalDifferentAndEmpty(MainWindow^ scanner) {
	String^ root = NewTestDirectory("content");
	try {
		array<Byte>^ identical = gcnew array<Byte>(1024);
		for (int i = 0; i < identical->Length; i++) identical[i] = static_cast<Byte>(i % 251);
		String^ sameA = Path::Combine(root, "same-a.bin");
		String^ sameB = Path::Combine(root, "same-b.bin");
		File::WriteAllBytes(sameA, identical);
		File::WriteAllBytes(sameB, identical);
		String^ differentA = Path::Combine(root, "different-a.bin");
		String^ differentB = Path::Combine(root, "different-b.bin");
		File::WriteAllBytes(differentA, gcnew array<Byte>(1024));
		array<Byte>^ nonzero = gcnew array<Byte>(1024);
		for (int i = 0; i < nonzero->Length; i++) nonzero[i] = 0x7f;
		File::WriteAllBytes(differentB, nonzero);
		String^ emptyA = Path::Combine(root, "empty-a.dat");
		String^ emptyB = Path::Combine(root, "empty-b.dat");
		File::WriteAllBytes(emptyA, gcnew array<Byte>(0));
		File::WriteAllBytes(emptyB, gcnew array<Byte>(0));

		DuplicateScanResult^ result = scanner->ScanForTesting(root, gcnew ScanOptions());
		AssertTest(HasDuplicatePair(result, sameA, sameB), "Identical files were not grouped.");
		AssertTest(!HasDuplicatePair(result, differentA, differentB), "Same-size different files were incorrectly grouped.");
		AssertTest(HasDuplicatePair(result, emptyA, emptyB), "Empty duplicate files were not grouped.");
	}
	finally {
		Directory::Delete(root, true);
	}
}

static void TestFiltersAndExcludedFolders(MainWindow^ scanner) {
	String^ root = NewTestDirectory("filters");
	try {
		String^ included = Path::Combine(root, "included");
		String^ excluded = Path::Combine(root, "excluded");
		Directory::CreateDirectory(included);
		Directory::CreateDirectory(excluded);
		String^ textA = Path::Combine(included, "a.txt");
		String^ textB = Path::Combine(included, "b.txt");
		String^ binaryA = Path::Combine(included, "a.bin");
		String^ binaryB = Path::Combine(included, "b.bin");
		File::WriteAllBytes(textA, gcnew array<Byte> { 10, 20, 30 });
		File::WriteAllBytes(textB, gcnew array<Byte> { 10, 20, 30 });
		File::WriteAllBytes(binaryA, gcnew array<Byte> { 10, 20, 30 });
		File::WriteAllBytes(binaryB, gcnew array<Byte> { 10, 20, 30 });
		String^ excludedA = Path::Combine(excluded, "hidden-a.txt");
		String^ excludedB = Path::Combine(excluded, "hidden-b.txt");
		File::WriteAllBytes(excludedA, gcnew array<Byte> { 8, 8, 8 });
		File::WriteAllBytes(excludedB, gcnew array<Byte> { 8, 8, 8 });

		ScanOptions^ options = gcnew ScanOptions();
		options->ExtensionFilter = "txt";
		options->HasMinimumSize = true;
		options->MinimumSize = 3;
		options->HasMaximumSize = true;
		options->MaximumSize = 3;
		options->ExcludedDirectories->Add(excluded);
		DuplicateScanResult^ result = scanner->ScanForTesting(root, options);
		AssertTest(HasDuplicatePair(result, textA, textB), "Extension/size filters hid eligible duplicate files.");
		AssertTest(!HasDuplicatePair(result, binaryA, binaryB), "Extension filter included disallowed files.");
		AssertTest(result->FilteredFiles == 2, "Filtered file count was not reported accurately.");
		AssertTest(!HasDuplicatePair(result, excludedA, excludedB), "An excluded directory was scanned.");
	}
	finally {
		Directory::Delete(root, true);
	}
}

static void TestRemovalHashValidation(MainWindow^ scanner) {
	String^ root = NewTestDirectory("delete-check");
	try {
		String^ originalPath = Path::Combine(root, "original.bin");
		String^ duplicatePath = Path::Combine(root, "duplicate.bin");
		array<Byte>^ content = gcnew array<Byte> { 2, 4, 6, 8, 10, 12, 14, 16 };
		File::WriteAllBytes(originalPath, content);
		File::WriteAllBytes(duplicatePath, content);
		DuplicateScanResult^ result = scanner->ScanForTesting(root, gcnew ScanOptions());
		Duplify::FileInfo^ duplicate = FindFile(result, duplicatePath);
		AssertTest(duplicate != nullptr, "The duplicate was missing from scan results.");
		String^ reason;
		AssertTest(scanner->ValidateFileForTesting(duplicate, reason), "An unchanged file failed deletion validation.");
		DateTime capturedWriteTime = File::GetLastWriteTime(duplicatePath);
		File::WriteAllBytes(duplicatePath, gcnew array<Byte> { 9, 7, 5, 3, 1, 0, 2, 4 });
		File::SetLastWriteTime(duplicatePath, capturedWriteTime);
		AssertTest(File::GetLastWriteTime(duplicatePath) == capturedWriteTime, "The test filesystem could not restore the captured timestamp.");
		AssertTest(!scanner->ValidateFileForTesting(duplicate, reason), "Changed content with restored metadata passed deletion validation.");
		AssertTest(reason->Contains("SHA-256"), "Hash mismatch was not explained to the user.");
	}
	finally {
		Directory::Delete(root, true);
	}
}

static void TestProtectedFolders(MainWindow^ scanner) {
	String^ root = NewTestDirectory("protected");
	try {
		String^ protectedPath = Path::Combine(root, "protected");
		Directory::CreateDirectory(protectedPath);
		String^ first = Path::Combine(protectedPath, "first.bin");
		String^ second = Path::Combine(protectedPath, "second.bin");
		File::WriteAllBytes(first, gcnew array<Byte> { 2, 2, 2, 2 });
		File::WriteAllBytes(second, gcnew array<Byte> { 2, 2, 2, 2 });
		File::SetAttributes(protectedPath, FileAttributes::Directory | FileAttributes::Hidden);
		DuplicateScanResult^ defaultResult = scanner->ScanForTesting(root, gcnew ScanOptions());
		AssertTest(HasSkippedPath(defaultResult, protectedPath, "oculta"), "A protected folder was not reported when excluded by default.");
		ScanOptions^ includeOptions = gcnew ScanOptions();
		includeOptions->IncludeProtectedDirectories = true;
		DuplicateScanResult^ includedResult = scanner->ScanForTesting(root, includeOptions);
		AssertTest(HasDuplicatePair(includedResult, first, second), "The include-protected option failed to scan a hidden folder.");
	}
	finally {
		String^ protectedPath = Path::Combine(root, "protected");
		if (Directory::Exists(protectedPath)) File::SetAttributes(protectedPath, FileAttributes::Directory);
		Directory::Delete(root, true);
	}
}

static void TestInaccessibleFile(MainWindow^ scanner) {
	String^ root = NewTestDirectory("locked");
	FileStream^ exclusiveLock = nullptr;
	try {
		String^ locked = Path::Combine(root, "locked.bin");
		String^ peer = Path::Combine(root, "peer.bin");
		array<Byte>^ content = gcnew array<Byte> { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
		File::WriteAllBytes(locked, content);
		File::WriteAllBytes(peer, content);
		exclusiveLock = gcnew FileStream(locked, FileMode::Open, FileAccess::ReadWrite, FileShare::None);
		DuplicateScanResult^ result = scanner->ScanForTesting(root, gcnew ScanOptions());
		AssertTest(HasSkippedPath(result, locked, "No se pudo leer"), "An exclusively locked file was not reported as skipped.");
	}
	finally {
		if (exclusiveLock != nullptr) delete exclusiveLock;
		Directory::Delete(root, true);
	}
}

static void TestModifiedDuringScan(MainWindow^ scanner) {
	String^ root = NewTestDirectory("modified");
	try {
		String^ changed = Path::Combine(root, "changed.bin");
		String^ peer = Path::Combine(root, "peer.bin");
		array<Byte>^ initial = gcnew array<Byte>(2048);
		for (int i = 0; i < initial->Length; i++) initial[i] = static_cast<Byte>(i % 127);
		File::WriteAllBytes(changed, initial);
		File::WriteAllBytes(peer, initial);
		TestMutationHook^ hook = gcnew TestMutationHook(changed);
		ScanOptions^ options = gcnew ScanOptions();
		options->BeforeHashForTesting = gcnew Action<String^>(hook, &TestMutationHook::ChangeTarget);
		DuplicateScanResult^ result = scanner->ScanForTesting(root, options);
		AssertTest(hook->HasChanged, "The controlled mutation did not run during scanning.");
		AssertTest(HasSkippedPath(result, changed, "modificado durante el escaneo"), "A file changed during scanning was not reported.");
		AssertTest(!HasDuplicatePair(result, changed, peer), "A file changed during scanning was included as a duplicate.");
	}
	finally {
		Directory::Delete(root, true);
	}
}

static void TestDirectoryLinks(MainWindow^ scanner, List<String^>^ log) {
	String^ root = NewTestDirectory("links");
	try {
		String^ content = Path::Combine(root, "content");
		Directory::CreateDirectory(content);
		File::WriteAllBytes(Path::Combine(content, "link-a.bin"), gcnew array<Byte> { 4, 5, 6, 7 });
		File::WriteAllBytes(Path::Combine(content, "link-b.bin"), gcnew array<Byte> { 4, 5, 6, 7 });
		String^ cycle = Path::Combine(root, "cycle");
		if (!TestNativeMethods::CreateSymbolicLink(cycle, root, 1 | 2)) {
			log->Add(String::Format("SKIP directory links: Windows did not permit symlink creation (error {0}).",
				Marshal::GetLastWin32Error()));
			return;
		}

		DuplicateScanResult^ ignored = scanner->ScanForTesting(root, gcnew ScanOptions());
		AssertTest(ignored->SkippedLinkedDirectories > 0, "A directory link was not reported when links were disabled.");
		ScanOptions^ followOptions = gcnew ScanOptions();
		followOptions->FollowLinks = true;
		DuplicateScanResult^ followed = scanner->ScanForTesting(root, followOptions);
		AssertTest(HasDuplicatePair(followed, Path::Combine(content, "link-a.bin"), Path::Combine(content, "link-b.bin")),
			"Following a cyclic directory link lost files from the target directory.");
		log->Add("PASS directory links: ignore option and cycle guard.");
	}
	finally {
		Directory::Delete(root, true);
	}
}

int RunScannerTests() {
	List<String^>^ log = gcnew List<String^>();
	int failures = 0;
	MainWindow^ scanner = gcnew MainWindow();
	try {
		try {
			TestIdenticalDifferentAndEmpty(scanner);
			log->Add("PASS identical, same-size-different, and empty files");
		}
		catch (Exception^ ex) {
			failures++;
			log->Add("FAIL identical/same-size/empty: " + ex->Message);
		}
		try {
			TestFiltersAndExcludedFolders(scanner);
			log->Add("PASS extension/size filters and excluded folders");
		}
		catch (Exception^ ex) {
			failures++;
			log->Add("FAIL filters/exclusions: " + ex->Message);
		}
		try {
			TestRemovalHashValidation(scanner);
			log->Add("PASS deletion validation checks fresh SHA-256");
		}
		catch (Exception^ ex) {
			failures++;
			log->Add("FAIL deletion validation: " + ex->Message);
		}
		try {
			TestProtectedFolders(scanner);
			log->Add("PASS protected folders are configurable");
		}
		catch (Exception^ ex) {
			failures++;
			log->Add("FAIL protected folders: " + ex->Message);
		}
		try {
			TestInaccessibleFile(scanner);
			log->Add("PASS inaccessible file is reported");
		}
		catch (Exception^ ex) {
			failures++;
			log->Add("FAIL inaccessible file: " + ex->Message);
		}
		try {
			TestModifiedDuringScan(scanner);
			log->Add("PASS file modified during scan is reported");
		}
		catch (Exception^ ex) {
			failures++;
			log->Add("FAIL scan-time modification: " + ex->Message);
		}
		try {
			TestDirectoryLinks(scanner, log);
		}
		catch (Exception^ ex) {
			failures++;
			log->Add("FAIL directory links: " + ex->Message);
		}
	}
	finally {
		delete scanner;
	}

	String^ logPath = Path::Combine(Environment::GetEnvironmentVariable("TEMP"), "Duplify-self-test.log");
	File::WriteAllLines(logPath, log->ToArray(), gcnew System::Text::UTF8Encoding(true));
	return failures == 0 ? 0 : 1;
}
