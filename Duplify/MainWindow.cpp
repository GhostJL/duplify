#include "MainWindow.h"
#include <Windows.h>
#include <shellapi.h>
#include <msclr/marshal.h>
#pragma comment(lib, "shell32.lib")

using namespace System;
using namespace System::IO;
using namespace System::Windows::Forms;
using namespace System::Collections::Generic;
using namespace System::Drawing;
using namespace System::Security::Cryptography;
using namespace System::Text;
using namespace System::Runtime::InteropServices;
using namespace msclr::interop;

[STAThread]
int main(array<String^>^ args) {
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    Duplify::MainWindow^ form = gcnew Duplify::MainWindow();
    Application::Run(form);
    return 0;
}

namespace Duplify {

    void MainWindow::DetermineOriginal(List<FileInfo^>^ files) {
        if (files->Count == 0) return;
        if (files->Count == 1) {
            files[0]->IsOriginal = true;
            return;
        }

        array<int>^ scores = gcnew array<int>(files->Count);
        DateTime oldestDate = DateTime::MaxValue;
        long long maxSize = 0;

        // Primero encontrar la fecha más antigua y tamaño máximo
        for (int i = 0; i < files->Count; i++) {
            if (files[i]->CreationTime < oldestDate) {
                oldestDate = files[i]->CreationTime;
            }
            if (files[i]->Size > maxSize) {
                maxSize = files[i]->Size;
            }
        }

        for (int i = 0; i < files->Count; i++) {
            try {
                int score = 0;
                String^ path = files[i]->FullPath->ToLower();
                String^ name = files[i]->Name->ToLower();
                String^ directory = Path::GetDirectoryName(path)->ToLower();

                // 1. FECHA DE CREACIÓN - PESO PRINCIPAL (40%)
                TimeSpan ageDifference = files[i]->CreationTime - oldestDate;
                if (ageDifference.TotalDays == 0) {
                    score += 400; // Máximo puntaje por ser el más antiguo
                }
                else {
                    // Reducción exponencial por diferencia de tiempo
                    double agePenalty = Math::Pow(1.2, ageDifference.TotalDays);
                    score += (int)(400 / agePenalty);
                }

                // 2. NOMBRE Y RUTA - INDICADORES DE ORIGINALIDAD (25%)
                // Puntos POSITIVOS por indicadores fuertes de originalidad
                if (name->Contains("original") || path->Contains("original")) score += 250;
                if (name->Contains("master") || path->Contains("master")) score += 220;
                if (name->Contains("source") || path->Contains("source")) score += 200;
                if (name->Contains("primary") || path->Contains("primary")) score += 180;

                // Indicadores moderados
                if (name->Contains("final") || name->Contains("definitivo")) score += 150;
                if (name->Contains("v1") || name->Contains("version1")) score += 120;
                if (name->Contains("main") || name->Contains("principal")) score += 100;

                // Puntos NEGATIVOS por indicadores de copia
                if (name->Contains("copy") || path->Contains("copy")) score -= 300;
                if (name->Contains("backup") || path->Contains("backup")) score -= 280;
                if (name->Contains("dup") || path->Contains("dup")) score -= 250;
                if (name->Contains("temp") || path->Contains("temp")) score -= 300;
                if (name->Contains("old") || path->Contains("old")) score -= 200;

                // 3. PATRONES DE NOMBRES DE COPIA (penalización fuerte)
                // Verificación manual de patrones de copia (sin regex para evitar problemas)
                bool hasCopyPattern = false;
                if (name->Contains("(1)") || name->Contains("(2)") || name->Contains("(3)") ||
                    name->Contains("(4)") || name->Contains("(5)") || name->Contains("(6)") ||
                    name->Contains("(7)") || name->Contains("(8)") || name->Contains("(9)")) {
                    hasCopyPattern = true;
                }
                if (name->Contains("_copy") || name->Contains("-copy") ||
                    name->Contains("_bak") || name->Contains("-bak") ||
                    name->Contains("_old") || name->Contains("-old") ||
                    name->Contains("_new") || name->Contains("-new")) {
                    hasCopyPattern = true;
                }

                if (hasCopyPattern) {
                    score -= 350;
                }

                // 4. UBICACIÓN DEL ARCHIVO (15%)
                // Preferir ubicaciones que no sean carpetas de backup/temp
                if (!directory->Contains("backup") && !directory->Contains("temp") &&
                    !directory->Contains("old") && !directory->Contains("copias") &&
                    !directory->Contains("dup") && !directory->Contains("temporal")) {
                    score += 150;
                }

                // Preferir ubicaciones en raíz o carpetas principales
                if (directory->EndsWith(":\\") || directory->Contains("\\documents\\") ||
                    directory->Contains("\\pictures\\") || directory->Contains("\\projects\\") ||
                    directory->Contains("\\photos\\") || directory->Contains("\\images\\")) {
                    score += 50;
                }

                // 5. ATRIBUTOS DEL ARCHIVO (10%)
                try {
                    FileAttributes attr = File::GetAttributes(files[i]->FullPath);
                    if (attr.HasFlag(FileAttributes::ReadOnly)) score += 100; // Read-only suele ser original
                    if (!attr.HasFlag(FileAttributes::Hidden)) score += 50;   // No oculto
                    if (!attr.HasFlag(FileAttributes::Temporary)) score += 75; // No temporal
                    if (attr.HasFlag(FileAttributes::Archive)) score += 25;    // Atributo archive

                    // Atributo de sistema suele indicar archivos del sistema, no originales del usuario
                    if (attr.HasFlag(FileAttributes::System)) score -= 100;
                }
                catch (Exception^) {
                    // Si no se pueden leer atributos, continuar
                }

                // 6. TAMAÑO DEL ARCHIVO (10%)
                if (maxSize > 0) {
                    double sizeRatio = (double)files[i]->Size / maxSize;
                    score += (int)(100 * sizeRatio); // Hasta 100 puntos por tamaño
                }

                // 7. FECHA DE MODIFICACIÓN (bonus/penalización)
                // Si fue modificado mucho después de su creación, probablemente es copia
                TimeSpan modifyAfterCreate = files[i]->LastWriteTime - files[i]->CreationTime;
                if (modifyAfterCreate.TotalDays > 30) {
                    score -= 100; // Modificado mucho después de creación
                }

                scores[i] = score;
            }
            catch (Exception^) {
                scores[i] = INT_MIN; // Puntaje mínimo en caso de error
            }
        }

        // DEBUG: Mostrar scores para verificación
        for (int i = 0; i < files->Count; i++) {
            Console::WriteLine("File: {0}, Score: {1}, Date: {2}",
                files[i]->Name, scores[i], files[i]->CreationTime);
        }

        // Encontrar el mejor candidato con criterios de desempate deterministas
        int bestIndex = 0;
        for (int i = 1; i < files->Count; i++) {
            if (scores[i] > scores[bestIndex]) {
                bestIndex = i;
                continue;
            }
            if (scores[i] < scores[bestIndex]) {
                continue;
            }

            FileInfo^ candidate = files[i];
            FileInfo^ current = files[bestIndex];

            if (candidate->CreationTime < current->CreationTime) {
                bestIndex = i;
            }
            else if (candidate->CreationTime == current->CreationTime) {
                if (candidate->LastWriteTime < current->LastWriteTime) {
                    bestIndex = i;
                }
                else if (candidate->LastWriteTime == current->LastWriteTime) {
                    if (candidate->Size > current->Size) {
                        bestIndex = i;
                    }
                    else if (candidate->Size == current->Size) {
                        String^ candidateName = candidate->Name->ToLower();
                        String^ currentName = current->Name->ToLower();

                        bool candidateIsCopy = candidateName->Contains("copy") || candidateName->Contains("bak") ||
                            candidateName->Contains("(1)") || candidateName->Contains("(2)");
                        bool currentIsCopy = currentName->Contains("copy") || currentName->Contains("bak") ||
                            currentName->Contains("(1)") || currentName->Contains("(2)");

                        if (candidateIsCopy != currentIsCopy) {
                            if (!candidateIsCopy) bestIndex = i;
                        }
                        else if (String::Compare(candidate->FullPath, current->FullPath, true) < 0) {
                            bestIndex = i;
                        }
                    }
                }
            }
        }

        // Marcar como original
        files[bestIndex]->IsOriginal = true;

        // DEBUG: Mostrar el archivo seleccionado
        Console::WriteLine("SELECTED AS ORIGINAL: {0} (Score: {1})",
            files[bestIndex]->Name, scores[bestIndex]);

        // Marcar TODOS los demás archivos como NO originales (duplicados)
        for (int i = 0; i < files->Count; i++) {
            if (i != bestIndex) {
                files[i]->IsOriginal = false;
            }
        }
    }
    int MainWindow::CompareByCreationTime(FileInfo^ a, FileInfo^ b) {
        return a->CreationTime.CompareTo(b->CreationTime);
    }

    void MainWindow::InitializeTreeView() {
        treeview_files->Nodes->Clear();

        // Configuración básica
        treeview_files->FullRowSelect = true;
        treeview_files->HideSelection = false;
        treeview_files->CheckBoxes = true;
        treeview_files->ShowLines = true;
        treeview_files->ShowPlusMinus = true;
        treeview_files->ShowRootLines = true;

        // QUITAR el Dock completamente
        // treeview_files->Dock = DockStyle::None;

        imageList = gcnew ImageList();
        imageList->ImageSize = System::Drawing::Size(16, 16);
        treeview_files->ImageList = imageList;
    }

    void MainWindow::InitializeBackgroundWorker() {
        scanWorker = gcnew BackgroundWorker();
        scanWorker->WorkerReportsProgress = true;
        scanWorker->WorkerSupportsCancellation = true;

        scanWorker->DoWork += gcnew DoWorkEventHandler(this, &MainWindow::scanWorker_DoWork);
        scanWorker->ProgressChanged += gcnew ProgressChangedEventHandler(this, &MainWindow::scanWorker_ProgressChanged);
        scanWorker->RunWorkerCompleted += gcnew RunWorkerCompletedEventHandler(this, &MainWindow::scanWorker_RunWorkerCompleted);
    }

    String^ MainWindow::CalculateFileHash(String^ filePath) {
        try {
            FileStream^ stream = gcnew FileStream(filePath, FileMode::Open, FileAccess::Read,
                FileShare::ReadWrite);
            SHA256^ sha256 = SHA256::Create();

            array<Byte>^ hashBytes = sha256->ComputeHash(stream);
            StringBuilder^ sb = gcnew StringBuilder(hashBytes->Length * 2);

            for each (Byte b in hashBytes) {
                sb->Append(b.ToString("x2"));
            }

            stream->Close();
            delete sha256;
            return sb->ToString();
        }
        catch (Exception^) {
            return nullptr;
        }
    }

    // Implementar ambos métodos
    String^ MainWindow::FormatFileSize(long long bytes) {
        return FormatFileSize(bytes, true); // Por defecto con unidades
    }

    String^ MainWindow::FormatFileSize(long long bytes, bool includeUnits) {
        array<String^>^ sizes = { "B", "KB", "MB", "GB", "TB" };
        double len = static_cast<double>(bytes);
        int order = 0;

        while (len >= 1024 && order < sizes->Length - 1) {
            order++;
            len = len / 1024;
        }

        if (includeUnits) {
            return String::Format("{0:0.##} {1}", len, sizes[order]);
        }
        else {
            return String::Format("{0:0.##}", len);
        }
    }

    void MainWindow::AddGroupToTreeView(String^ hash, List<FileInfo^>^ files) {
        if (files->Count < 2) return;

        // Primero determinar cuál es el archivo original usando nuestra lógica
        DetermineOriginal(files);

        // Encontrar el archivo original en la lista
        FileInfo^ original = nullptr;
        for each (FileInfo ^ file in files) {
            if (file->IsOriginal) {
                original = file;
                break;
            }
        }

        // Si por alguna razón no se encontró original, tomar el primero
        if (original == nullptr) {
            original = files[0];
            original->IsOriginal = true;
        }

        // Calcular tamaño total de duplicados en este grupo
        long long totalDuplicateSizeInGroup = 0;
        for each (FileInfo ^ file in files) {
            if (!file->IsOriginal) {
                totalDuplicateSizeInGroup += file->Size;
            }
        }

        TreeNode^ parentNode = gcnew TreeNode();
        parentNode->Tag = original;
        parentNode->BackColor = Color::LightGreen;

        // Formato completo para el nodo padre (original)
        String^ fileType = Path::GetExtension(original->Name)->ToUpper();
        if (fileType->Length > 0) fileType = fileType->Substring(1); // Quitar el punto

        parentNode->Text = String::Format("{0} | {1} | {2} | {3} | ORIGINAL | {4}",
            original->Name,
            fileType,
            FormatFileSize(original->Size),
            FormatFileSize(totalDuplicateSizeInGroup),
            Path::GetDirectoryName(original->FullPath)
        );

        // Agregar todos los archivos duplicados como hijos
        for (int i = 0; i < files->Count; i++) {
            if (files[i] != original) {
                AddFileToTreeView(files[i], false, parentNode, totalDuplicateSizeInGroup);
            }
        }

        treeview_files->Nodes->Add(parentNode);
        parentNode->Expand();
    }

    void MainWindow::AddFileToTreeView(FileInfo^ fileInfo, bool isOriginal, TreeNode^ parentNode, long long groupDuplicateSize) {
        TreeNode^ node = gcnew TreeNode();
        node->Tag = fileInfo;
        node->BackColor = isOriginal ? Color::LightGreen : Color::LightPink;

        // Formato completo para los nodos
        String^ fileType = Path::GetExtension(fileInfo->Name)->ToUpper();
        if (fileType->Length > 0) fileType = fileType->Substring(1); // Quitar el punto

        node->Text = String::Format("{0} | {1} | {2} | {3} | {4} | {5}",
            fileInfo->Name,
            fileType,
            FormatFileSize(fileInfo->Size),
            FormatFileSize(groupDuplicateSize),
            isOriginal ? "ORIGINAL" : "DUPLICADO",
            Path::GetDirectoryName(fileInfo->FullPath)
        );

        if (parentNode == nullptr) {
            treeview_files->Nodes->Add(node);
        }
        else {
            parentNode->Nodes->Add(node);
        }

        if (!isOriginal) {
            totalDuplicateSize += fileInfo->Size;
            duplicateCount++;
        }
    }

    // También necesitarás actualizar la función para archivos individuales (sin grupo)
    void MainWindow::AddSingleFileToTreeView(FileInfo^ fileInfo) {
        String^ fileType = Path::GetExtension(fileInfo->Name)->ToUpper();
        if (fileType->Length > 0) fileType = fileType->Substring(1);

        TreeNode^ node = gcnew TreeNode();
        node->Tag = fileInfo;
        node->BackColor = Color::LightGray; // Color diferente para archivos únicos
        node->Text = String::Format("{0} | {1} | {2} | 0 B | ÚNICO | {3}",
            fileInfo->Name,
            fileType,
            FormatFileSize(fileInfo->Size),
            Path::GetDirectoryName(fileInfo->FullPath)
        );

        treeview_files->Nodes->Add(node);
    }



    void MainWindow::UpdateStats() {
        array<String^>^ sizes = { "B", "KB", "MB", "GB", "TB" };
        double len = static_cast<double>(totalDuplicateSize);
        int order = 0;

        while (len >= 1024 && order < sizes->Length - 1) {
            order++;
            len = len / 1024;
        }
        size->Text = FormatFileSize(totalDuplicateSize, false); // Sin unidades
        size_units->Text = sizes[order];
        quantity->Text = duplicateCount.ToString();
    }

    void MainWindow::MostrarVistaPrevia(String^ ruta) {
        try {
            picture_preview->Visible = false;
            text_preview->Visible = false;
            pdf_preview->Visible = false;
            video_preview->Visible = false;

            for each (Control ^ control in panel_preview->Controls) {
                if (dynamic_cast<Label^>(control) && control->Text == "Vista previa no disponible") {
                    control->Visible = false;
                }
            }

            String^ ext = Path::GetExtension(ruta)->ToLower();

            if (ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".gif" || ext == ".bmp") {
                if (picture_preview->Image != nullptr) {
                    delete picture_preview->Image;
                    picture_preview->Image = nullptr;
                }
                FileStream^ fs = gcnew FileStream(ruta, FileMode::Open, FileAccess::Read, FileShare::ReadWrite);
                picture_preview->Image = Image::FromStream(fs);
                fs->Close();
                picture_preview->Visible = true;
            }
            else if (ext == ".mp4" || ext == ".avi" || ext == ".mov" || ext == ".wmv") {
                video_preview->URL = ruta;
                video_preview->Visible = true;
            }
            else if (ext == ".txt" || ext == ".log" || ext == ".ini") {
                text_preview->Text = File::ReadAllText(ruta);
                text_preview->Visible = true;
            }
            else if (ext == ".pdf") {
                pdf_preview->Navigate(ruta);
                pdf_preview->Visible = true;
            }
            else {
                for each (Control ^ control in panel_preview->Controls) {
                    if (dynamic_cast<Label^>(control) && control->Text == "Vista previa no disponible") {
                        control->Visible = true;
                        control->BringToFront();
                        break;
                    }
                }
            }
        }
        catch (Exception^) {
            for each (Control ^ control in panel_preview->Controls) {
                if (dynamic_cast<Label^>(control)) {
                    control->Text = "Error al cargar vista previa";
                    control->Visible = true;
                    control->BringToFront();
                    break;
                }
            }
        }
    }

    
    int MainWindow::SelectAllDuplicateNodes(TreeNodeCollection^ nodes) {
        int selectedCount = 0;
        for each (TreeNode ^ node in nodes) {
            if (node->Tag != nullptr) {
                FileInfo^ fileInfo = safe_cast<FileInfo^>(node->Tag);
                if (!fileInfo->IsOriginal) {
                    node->Checked = true;
                    selectedCount++;
                }
            }
            if (node->Nodes->Count > 0) {
                selectedCount += SelectAllDuplicateNodes(node->Nodes);
            }
        }
        return selectedCount;
    }

    
    // Método para recolectar todos los nodos checked recursivamente
    void MainWindow::CollectCheckedNodes(TreeNodeCollection^ nodes, List<TreeNode^>^ result) {
        for each (TreeNode ^ node in nodes) {
            if (node->Checked && node->Tag != nullptr) {
                FileInfo^ fileInfo = safe_cast<FileInfo^>(node->Tag);
                if (!fileInfo->IsOriginal) {
                    result->Add(node);
                }
            }

            if (node->Nodes->Count > 0) {
                CollectCheckedNodes(node->Nodes, result);
            }
        }
    }

    void MainWindow::MoveFileToRecycleBin(String^ filePath) {
        try {
            pin_ptr<const wchar_t> nativePath = PtrToStringChars(filePath);

            int pathLength = filePath->Length;
            wchar_t* buffer = new wchar_t[pathLength + 2];

            wcscpy_s(buffer, pathLength + 1, nativePath);
            buffer[pathLength] = L'\0';
            buffer[pathLength + 1] = L'\0';

            SHFILEOPSTRUCTW fileOp;
            ZeroMemory(&fileOp, sizeof(fileOp));

            fileOp.wFunc = FO_DELETE;
            fileOp.pFrom = buffer;
            fileOp.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;

            int result = SHFileOperationW(&fileOp);
            delete[] buffer;

            if (result != 0) {
                throw gcnew Exception("Error al mover a la papelera. Código: " + result);
            }
        }
        catch (Exception^ ex) {
            throw gcnew Exception("No se pudo mover el archivo a la papelera: " + ex->Message);
        }
    }

    void MainWindow::ClearPreviewIfSelected(String^ path) {
        if (picture_preview->Image != nullptr) {
            delete picture_preview->Image;
            picture_preview->Image = nullptr;
            picture_preview->Visible = false;
        }

        if (video_preview->URL != nullptr && video_preview->URL->Equals(path)) {
            video_preview->close();
            video_preview->URL = "";
            video_preview->Visible = false;
        }

        if (pdf_preview->Url != nullptr && pdf_preview->Url->LocalPath->Equals(path)) {
            pdf_preview->Navigate("about:blank");
            pdf_preview->Visible = false;
        }

        if (text_preview->Visible) {
            text_preview->Clear();
            text_preview->Visible = false;
        }
    }
}