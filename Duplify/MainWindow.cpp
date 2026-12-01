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
        treeview_files->FullRowSelect = true;
        treeview_files->HideSelection = false;
        treeview_files->CheckBoxes = true;
        treeview_files->ShowLines = false;
        treeview_files->ShowPlusMinus = true;
        treeview_files->ShowRootLines = false;
        treeview_files->BorderStyle = BorderStyle::None;
        treeview_files->ItemHeight = 28;
        treeview_files->BackColor = Color::White;
        treeview_files->ForeColor = Color::FromArgb(51, 65, 85);
        treeview_files->Font = gcnew Drawing::Font("Segoe UI", 9.0f);

        imageList = gcnew ImageList();
        imageList->ImageSize = System::Drawing::Size(16, 16);
        treeview_files->ImageList = imageList;
    }

    void MainWindow::ApplyModernTheme() {
        Color background = Color::FromArgb(245, 247, 250);
        Color primary = Color::FromArgb(37, 99, 235);
        Color textPrimary = Color::FromArgb(30, 41, 59);
        Color textSecondary = Color::FromArgb(100, 116, 139);
        Color border = Color::FromArgb(226, 232, 240);
        Drawing::Font^ bodyFont = gcnew Drawing::Font("Segoe UI", 9.0f);
        Drawing::Font^ sectionFont = gcnew Drawing::Font("Segoe UI Semibold", 10.0f);

        this->SuspendLayout();
        this->Controls->Clear();
        this->BackColor = background;
        this->Font = bodyFont;
        this->Text = L"Duplify — Buscador de duplicados";
        this->StartPosition = FormStartPosition::CenterScreen;
        this->ClientSize = Drawing::Size(1280, 760);
        this->MinimumSize = Drawing::Size(960, 640);

        TableLayoutPanel^ layout = gcnew TableLayoutPanel();
        layout->Dock = DockStyle::Fill;
        layout->Padding = System::Windows::Forms::Padding(24, 18, 24, 18);
        layout->ColumnCount = 1;
        layout->RowCount = 4;
        layout->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f));
        layout->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 58.0f));
        layout->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 50.0f));
        layout->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));
        layout->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 68.0f));

        Panel^ header = gcnew Panel();
        header->Dock = DockStyle::Fill;
        Label^ title = gcnew Label();
        title->Text = L"Duplify";
        title->Font = gcnew Drawing::Font("Segoe UI Semibold", 20.0f);
        title->ForeColor = textPrimary;
        title->AutoSize = true;
        title->Location = Drawing::Point(0, 0);
        Label^ subtitle = gcnew Label();
        subtitle->Text = L"Encuentra y administra archivos duplicados";
        subtitle->Font = bodyFont;
        subtitle->ForeColor = textSecondary;
        subtitle->AutoSize = true;
        subtitle->Location = Drawing::Point(2, 34);
        header->Controls->Add(subtitle);
        header->Controls->Add(title);

        FlowLayoutPanel^ actions = gcnew FlowLayoutPanel();
        actions->Dock = DockStyle::Fill;
        actions->FlowDirection = FlowDirection::LeftToRight;
        actions->WrapContents = false;
        actions->Padding = System::Windows::Forms::Padding(0, 5, 0, 5);
        actions->BackColor = background;
        actions->Controls->Add(btn_select_location);
        actions->Controls->Add(btn_select_duplicates);
        actions->Controls->Add(btn_clear_selection);
        actions->Controls->Add(btn_move_trash);
        actions->Controls->Add(btn_permanently_delete);
        actions->Controls->Add(btn_cancel_scan);

        array<Button^>^ buttons = { btn_select_location, btn_select_duplicates, btn_clear_selection,
            btn_move_trash, btn_permanently_delete, btn_cancel_scan };
        for each (Button ^ button in buttons) {
            button->AutoSize = false;
            int buttonWidth = button == btn_select_location ? 144 :
                (button == btn_select_duplicates ? 148 :
                    (button == btn_clear_selection ? 116 :
                        (button == btn_move_trash ? 132 :
                            (button == btn_permanently_delete ? 165 : 124))));
            button->Size = Drawing::Size(buttonWidth, 38);
            button->Margin = System::Windows::Forms::Padding(0, 0, 10, 0);
            button->Padding = System::Windows::Forms::Padding(10, 0, 10, 0);
            button->Font = gcnew Drawing::Font("Segoe UI Semibold", 9.0f);
            button->FlatStyle = FlatStyle::Flat;
            button->FlatAppearance->BorderSize = 0;
            button->UseVisualStyleBackColor = false;
            button->Cursor = Cursors::Hand;
        }
        btn_select_location->Text = L"Seleccionar carpeta";
        btn_select_location->BackColor = primary;
        btn_select_location->ForeColor = Color::White;
        btn_select_location->FlatAppearance->MouseOverBackColor = Color::FromArgb(29, 78, 216);
        btn_select_duplicates->Text = L"Seleccionar duplicados";
        btn_select_duplicates->BackColor = Color::White;
        btn_select_duplicates->ForeColor = textPrimary;
        btn_select_duplicates->FlatAppearance->BorderSize = 1;
        btn_select_duplicates->FlatAppearance->BorderColor = border;
        btn_select_duplicates->FlatAppearance->MouseOverBackColor = Color::FromArgb(241, 245, 249);
        btn_clear_selection->Text = L"Limpiar selección";
        btn_clear_selection->BackColor = Color::White;
        btn_clear_selection->ForeColor = textSecondary;
        btn_clear_selection->FlatAppearance->BorderSize = 1;
        btn_clear_selection->FlatAppearance->BorderColor = border;
        btn_clear_selection->FlatAppearance->MouseOverBackColor = Color::FromArgb(241, 245, 249);
        btn_move_trash->Text = L"Mover a papelera";
        btn_move_trash->BackColor = Color::FromArgb(255, 247, 237);
        btn_move_trash->ForeColor = Color::FromArgb(180, 83, 9);
        btn_move_trash->FlatAppearance->MouseOverBackColor = Color::FromArgb(254, 243, 199);
        btn_permanently_delete->Text = L"Eliminar permanentemente";
        btn_permanently_delete->BackColor = Color::FromArgb(254, 242, 242);
        btn_permanently_delete->ForeColor = Color::FromArgb(185, 28, 28);
        btn_permanently_delete->FlatAppearance->MouseOverBackColor = Color::FromArgb(254, 226, 226);
        btn_cancel_scan->Text = L"Cancelar escaneo";
        btn_cancel_scan->Visible = true;
        btn_cancel_scan->BackColor = Color::FromArgb(241, 245, 249);
        btn_cancel_scan->ForeColor = textSecondary;
        btn_cancel_scan->FlatAppearance->BorderSize = 1;
        btn_cancel_scan->FlatAppearance->BorderColor = border;

        TableLayoutPanel^ content = gcnew TableLayoutPanel();
        content->Dock = DockStyle::Fill;
        content->ColumnCount = 2;
        content->RowCount = 1;
        content->Padding = System::Windows::Forms::Padding(0, 6, 0, 6);
        content->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 64.0f));
        content->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 36.0f));
        content->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));

        TableLayoutPanel^ resultsCard = gcnew TableLayoutPanel();
        resultsCard->Dock = DockStyle::Fill;
        resultsCard->BackColor = Color::White;
        resultsCard->Padding = System::Windows::Forms::Padding(12);
        resultsCard->Margin = System::Windows::Forms::Padding(0, 0, 8, 0);
        resultsCard->BorderStyle = BorderStyle::FixedSingle;
        resultsCard->ColumnCount = 1;
        resultsCard->RowCount = 2;
        resultsCard->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f));
        resultsCard->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 36.0f));
        resultsCard->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));
        Label^ resultsTitle = gcnew Label();
        resultsTitle->Text = L"Resultados";
        resultsTitle->Font = sectionFont;
        resultsTitle->ForeColor = textPrimary;
        resultsTitle->Dock = DockStyle::Fill;
        resultsTitle->TextAlign = ContentAlignment::MiddleLeft;
        treeview_files->Dock = DockStyle::Fill;
        treeview_files->Margin = System::Windows::Forms::Padding(0);
        resultsCard->Controls->Add(resultsTitle, 0, 0);
        resultsCard->Controls->Add(treeview_files, 0, 1);

        TableLayoutPanel^ previewCard = gcnew TableLayoutPanel();
        previewCard->Dock = DockStyle::Fill;
        previewCard->BackColor = Color::White;
        previewCard->Padding = System::Windows::Forms::Padding(12);
        previewCard->Margin = System::Windows::Forms::Padding(8, 0, 0, 0);
        previewCard->BorderStyle = BorderStyle::FixedSingle;
        previewCard->ColumnCount = 1;
        previewCard->RowCount = 2;
        previewCard->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f));
        previewCard->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, 36.0f));
        previewCard->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));
        label2->Text = L"Vista previa";
        label2->Font = sectionFont;
        label2->ForeColor = textPrimary;
        label2->Dock = DockStyle::Fill;
        label2->TextAlign = ContentAlignment::MiddleLeft;
        panel_preview->Dock = DockStyle::Fill;
        panel_preview->Margin = System::Windows::Forms::Padding(0);
        panel_preview->BackColor = Color::White;
        text_preview->ReadOnly = true;
        text_preview->BorderStyle = BorderStyle::None;
        text_preview->BackColor = Color::FromArgb(248, 250, 252);
        text_preview->Font = gcnew Drawing::Font("Consolas", 9.0f);
        previewCard->Controls->Add(label2, 0, 0);
        previewCard->Controls->Add(panel_preview, 0, 1);
        content->Controls->Add(resultsCard, 0, 0);
        content->Controls->Add(previewCard, 1, 0);

        TableLayoutPanel^ footer = gcnew TableLayoutPanel();
        footer->Dock = DockStyle::Fill;
        footer->ColumnCount = 3;
        footer->RowCount = 1;
        footer->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 60.0f));
        footer->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 22.0f));
        footer->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 18.0f));
        footer->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));

        TableLayoutPanel^ statusCard = gcnew TableLayoutPanel();
        statusCard->Dock = DockStyle::Fill;
        statusCard->ColumnCount = 1;
        statusCard->RowCount = 2;
        statusCard->Padding = System::Windows::Forms::Padding(0, 4, 16, 4);
        statusCard->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f));
        statusCard->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 55.0f));
        statusCard->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 45.0f));
        label1->Text = L"Selecciona una carpeta para empezar";
        label1->Font = bodyFont;
        label1->ForeColor = textSecondary;
        label1->Dock = DockStyle::Fill;
        label1->TextAlign = ContentAlignment::MiddleLeft;
        progress_files->Dock = DockStyle::Fill;
        progress_files->Height = 8;
        progress_files->Margin = System::Windows::Forms::Padding(0, 4, 0, 0);
        progress_files->Style = ProgressBarStyle::Continuous;
        statusCard->Controls->Add(label1, 0, 0);
        statusCard->Controls->Add(progress_files, 0, 1);

        Panel^ sizeCard = gcnew Panel();
        sizeCard->Dock = DockStyle::Fill;
        sizeCard->Padding = System::Windows::Forms::Padding(10, 4, 4, 4);
        label3->Text = L"Espacio recuperable";
        label3->Font = gcnew Drawing::Font("Segoe UI", 8.0f);
        label3->ForeColor = textSecondary;
        label3->Location = Drawing::Point(10, 4);
        label3->AutoSize = true;
        FlowLayoutPanel^ sizeValue = gcnew FlowLayoutPanel();
        sizeValue->Dock = DockStyle::Bottom;
        sizeValue->Height = 32;
        sizeValue->WrapContents = false;
        sizeValue->FlowDirection = FlowDirection::LeftToRight;
        sizeValue->BackColor = Color::Transparent;
        size->Font = gcnew Drawing::Font("Segoe UI Semibold", 15.0f);
        size->ForeColor = textPrimary;
        size->AutoSize = true;
        size->Margin = System::Windows::Forms::Padding(0, 0, 3, 0);
        size_units->Font = bodyFont;
        size_units->ForeColor = textSecondary;
        size_units->AutoSize = true;
        size_units->Margin = System::Windows::Forms::Padding(0, 10, 0, 0);
        sizeValue->Controls->Add(size);
        sizeValue->Controls->Add(size_units);
        sizeCard->Controls->Add(sizeValue);
        sizeCard->Controls->Add(label3);

        Panel^ countCard = gcnew Panel();
        countCard->Dock = DockStyle::Fill;
        countCard->Padding = System::Windows::Forms::Padding(10, 4, 0, 4);
        label5->Text = L"Duplicados";
        label5->Font = gcnew Drawing::Font("Segoe UI", 8.0f);
        label5->ForeColor = textSecondary;
        label5->Location = Drawing::Point(10, 4);
        label5->AutoSize = true;
        quantity->Font = gcnew Drawing::Font("Segoe UI Semibold", 15.0f);
        quantity->ForeColor = textPrimary;
        quantity->AutoSize = true;
        quantity->Dock = DockStyle::Bottom;
        quantity->Location = Drawing::Point(10, 28);
        countCard->Controls->Add(quantity);
        countCard->Controls->Add(label5);

        footer->Controls->Add(statusCard, 0, 0);
        footer->Controls->Add(sizeCard, 1, 0);
        footer->Controls->Add(countCard, 2, 0);
        layout->Controls->Add(header, 0, 0);
        layout->Controls->Add(actions, 0, 1);
        layout->Controls->Add(content, 0, 2);
        layout->Controls->Add(footer, 0, 3);
        this->Controls->Add(layout);
        this->ResumeLayout(true);
        UpdateActionButtons();
    }

    void MainWindow::InitializeBackgroundWorker() {
        scanWorker = gcnew BackgroundWorker();
        scanWorker->WorkerReportsProgress = true;
        scanWorker->WorkerSupportsCancellation = true;

        scanWorker->DoWork += gcnew DoWorkEventHandler(this, &MainWindow::scanWorker_DoWork);
        scanWorker->ProgressChanged += gcnew ProgressChangedEventHandler(this, &MainWindow::scanWorker_ProgressChanged);
        scanWorker->RunWorkerCompleted += gcnew RunWorkerCompletedEventHandler(this, &MainWindow::scanWorker_RunWorkerCompleted);
    }

    String^ MainWindow::CalculateFileHash(String^ filePath, BackgroundWorker^ worker) {
        FileStream^ stream = nullptr;
        SHA256^ sha256 = nullptr;

        try {
            stream = gcnew FileStream(filePath, FileMode::Open, FileAccess::Read, FileShare::Read);
            sha256 = SHA256::Create();
            array<Byte>^ buffer = gcnew array<Byte>(1024 * 1024);
            int bytesRead = 0;

            while ((bytesRead = stream->Read(buffer, 0, buffer->Length)) > 0) {
                if (worker->CancellationPending) {
                    throw gcnew OperationCanceledException();
                }
                sha256->TransformBlock(buffer, 0, bytesRead, buffer, 0);
            }

            array<Byte>^ emptyBuffer = gcnew array<Byte>(0);
            sha256->TransformFinalBlock(emptyBuffer, 0, 0);
            array<Byte>^ hashBytes = sha256->Hash;
            StringBuilder^ sb = gcnew StringBuilder(hashBytes->Length * 2);

            for each (Byte b in hashBytes) {
                sb->Append(b.ToString("x2"));
            }

            return sb->ToString();
        }
        finally {
            if (stream != nullptr) delete stream;
            if (sha256 != nullptr) delete sha256;
        }
    }

    bool MainWindow::AreFilesIdentical(String^ firstPath, String^ secondPath, BackgroundWorker^ worker) {
        FileStream^ first = nullptr;
        FileStream^ second = nullptr;

        try {
            first = gcnew FileStream(firstPath, FileMode::Open, FileAccess::Read, FileShare::Read);
            second = gcnew FileStream(secondPath, FileMode::Open, FileAccess::Read, FileShare::Read);
            if (first->Length != second->Length) return false;

            array<Byte>^ firstBuffer = gcnew array<Byte>(64 * 1024);
            array<Byte>^ secondBuffer = gcnew array<Byte>(64 * 1024);

            while (true) {
                if (worker->CancellationPending) {
                    throw gcnew OperationCanceledException();
                }

                int firstRead = 0;
                int secondRead = 0;
                while (firstRead < firstBuffer->Length) {
                    int count = first->Read(firstBuffer, firstRead, firstBuffer->Length - firstRead);
                    if (count == 0) break;
                    firstRead += count;
                }
                while (secondRead < secondBuffer->Length) {
                    int count = second->Read(secondBuffer, secondRead, secondBuffer->Length - secondRead);
                    if (count == 0) break;
                    secondRead += count;
                }

                if (firstRead != secondRead) return false;
                if (firstRead == 0) return true;

                for (int i = 0; i < firstRead; i++) {
                    if (firstBuffer[i] != secondBuffer[i]) return false;
                }
            }
        }
        finally {
            if (first != nullptr) delete first;
            if (second != nullptr) delete second;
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
        parentNode->BackColor = Color::FromArgb(236, 253, 245);
        parentNode->ForeColor = Color::FromArgb(21, 94, 67);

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
        node->BackColor = isOriginal ? Color::FromArgb(236, 253, 245) : Color::FromArgb(255, 244, 242);
        node->ForeColor = isOriginal ? Color::FromArgb(21, 94, 67) : Color::FromArgb(153, 27, 27);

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

    void MainWindow::ClearCheckedNodes(TreeNodeCollection^ nodes) {
        for each (TreeNode ^ node in nodes) {
            node->Checked = false;
            if (node->Nodes->Count > 0) {
                ClearCheckedNodes(node->Nodes);
            }
        }
    }

    int MainWindow::CountCheckedDuplicateNodes(TreeNodeCollection^ nodes) {
        int checkedCount = 0;
        for each (TreeNode ^ node in nodes) {
            if (node->Checked && node->Tag != nullptr) {
                FileInfo^ fileInfo = safe_cast<FileInfo^>(node->Tag);
                if (!fileInfo->IsOriginal) checkedCount++;
            }
            checkedCount += CountCheckedDuplicateNodes(node->Nodes);
        }
        return checkedCount;
    }

    void MainWindow::UpdateActionButtons() {
        int checkedCount = CountCheckedDuplicateNodes(treeview_files->Nodes);
        bool isScanning = scanWorker != nullptr && scanWorker->IsBusy;
        btn_select_location->Enabled = !isScanning;
        btn_select_duplicates->Enabled = !isScanning && duplicateCount > 0;
        btn_clear_selection->Enabled = !isScanning && checkedCount > 0;
        btn_move_trash->Enabled = !isScanning && checkedCount > 0;
        btn_permanently_delete->Enabled = !isScanning && checkedCount > 0;
        btn_cancel_scan->Enabled = isScanning && !scanWorker->CancellationPending;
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