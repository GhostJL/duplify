#pragma once

#include "FileInfo.h"
namespace Duplify {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	using namespace System::Collections::Generic;
	using namespace System::IO;
	using namespace System::Security::Cryptography;
	using namespace System::Text;
	using namespace System::Threading;
	/// <summary>
	/// Resumen de MainWindow
	/// </summary>
	public ref class MainWindow : public System::Windows::Forms::Form
	{
	public:
		MainWindow(void)
		{
			InitializeComponent();
			InitializeTreeView();
			duplicateFiles = gcnew List<FileInfo^>();
		}
		void MostrarVistaPrevia(String^ ruta);
		void ClearPreviewIfSelected(String^ path);

	protected:
		/// <summary>
		/// Limpiar los recursos que se estén usando.
		/// </summary>
		~MainWindow()
		{
			if (components)
			{
				delete components;
			}
		}
	private:
		List<FileInfo^>^ duplicateFiles;
		long long totalDuplicateSize;
		int duplicateCount;
	private: System::Windows::Forms::Button^ btn_select_location;
	protected:

	private: System::Windows::Forms::Button^ btn_select_duplicates;
	protected:

	private: System::Windows::Forms::Button^ btn_move_trash;
	private: System::Windows::Forms::Button^ btn_permanently_delete;
	private: System::Windows::Forms::Panel^ panel_preview;



	private: System::Windows::Forms::TreeView^ treeview_files;
	private: System::Windows::Forms::ProgressBar^ progress_files;


	private: System::Windows::Forms::Label^ label1;
	private: System::Windows::Forms::Label^ label2;
	private: System::Windows::Forms::Label^ label3;
	private: System::Windows::Forms::Label^ size;

	private: System::Windows::Forms::Label^ label5;
	private: System::Windows::Forms::Label^ quantity;

	private: System::Windows::Forms::Label^ label7;
	private: System::Windows::Forms::Label^ label8;
	private: System::Windows::Forms::WebBrowser^ pdf_preview;
	private: System::Windows::Forms::PictureBox^ picture_preview;
	private: AxWMPLib::AxWindowsMediaPlayer^ video_preview;



	private: System::Windows::Forms::TextBox^ text_preview;
	private: System::Windows::Forms::Label^ size_units;
	private: System::Windows::Forms::FolderBrowserDialog^ folderDialog;
	private: System::ComponentModel::BackgroundWorker^ scanWorker;
	private: System::Windows::Forms::ImageList^ imageList;
	private: System::ComponentModel::IContainer^ components;



	private:
		/// <summary>
		/// Variable del diseñador necesaria.
		/// </summary>


#pragma region Windows Form Designer generated code
		/// <summary>
		/// Método necesario para admitir el Diseñador. No se puede modificar
		/// el contenido de este método con el editor de código.
		/// </summary>
		void InitializeComponent(void)
		{
			this->components = (gcnew System::ComponentModel::Container());
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(MainWindow::typeid));
			this->btn_select_location = (gcnew System::Windows::Forms::Button());
			this->btn_select_duplicates = (gcnew System::Windows::Forms::Button());
			this->btn_move_trash = (gcnew System::Windows::Forms::Button());
			this->btn_permanently_delete = (gcnew System::Windows::Forms::Button());
			this->panel_preview = (gcnew System::Windows::Forms::Panel());
			this->picture_preview = (gcnew System::Windows::Forms::PictureBox());
			this->video_preview = (gcnew AxWMPLib::AxWindowsMediaPlayer());
			this->text_preview = (gcnew System::Windows::Forms::TextBox());
			this->pdf_preview = (gcnew System::Windows::Forms::WebBrowser());
			this->treeview_files = (gcnew System::Windows::Forms::TreeView());
			this->progress_files = (gcnew System::Windows::Forms::ProgressBar());
			this->label1 = (gcnew System::Windows::Forms::Label());
			this->label2 = (gcnew System::Windows::Forms::Label());
			this->label3 = (gcnew System::Windows::Forms::Label());
			this->size = (gcnew System::Windows::Forms::Label());
			this->label5 = (gcnew System::Windows::Forms::Label());
			this->quantity = (gcnew System::Windows::Forms::Label());
			this->label7 = (gcnew System::Windows::Forms::Label());
			this->label8 = (gcnew System::Windows::Forms::Label());
			this->size_units = (gcnew System::Windows::Forms::Label());
			this->folderDialog = (gcnew System::Windows::Forms::FolderBrowserDialog());
			this->scanWorker = (gcnew System::ComponentModel::BackgroundWorker());
			this->imageList = (gcnew System::Windows::Forms::ImageList(this->components));
			this->panel_preview->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picture_preview))->BeginInit();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->video_preview))->BeginInit();
			this->SuspendLayout();
			// 
			// btn_select_location
			// 
			this->btn_select_location->Location = System::Drawing::Point(13, 13);
			this->btn_select_location->Name = L"btn_select_location";
			this->btn_select_location->Size = System::Drawing::Size(138, 26);
			this->btn_select_location->TabIndex = 0;
			this->btn_select_location->Text = L"Seleccionar carpeta";
			this->btn_select_location->UseVisualStyleBackColor = true;
			this->btn_select_location->Click += gcnew System::EventHandler(this, &MainWindow::btn_select_location_Click);
			// 
			// btn_select_duplicates
			// 
			this->btn_select_duplicates->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Right));
			this->btn_select_duplicates->Location = System::Drawing::Point(529, 13);
			this->btn_select_duplicates->Name = L"btn_select_duplicates";
			this->btn_select_duplicates->Size = System::Drawing::Size(86, 26);
			this->btn_select_duplicates->TabIndex = 1;
			this->btn_select_duplicates->Text = L"Duplciados";
			this->btn_select_duplicates->UseVisualStyleBackColor = true;
			this->btn_select_duplicates->Click += gcnew System::EventHandler(this, &MainWindow::btn_select_duplicates_Click);
			// 
			// btn_move_trash
			// 
			this->btn_move_trash->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Right));
			this->btn_move_trash->AutoSize = true;
			this->btn_move_trash->Location = System::Drawing::Point(703, 13);
			this->btn_move_trash->Name = L"btn_move_trash";
			this->btn_move_trash->Size = System::Drawing::Size(75, 26);
			this->btn_move_trash->TabIndex = 2;
			this->btn_move_trash->Text = L"Papelera";
			this->btn_move_trash->UseVisualStyleBackColor = true;
			this->btn_move_trash->Click += gcnew System::EventHandler(this, &MainWindow::btn_move_trash_Click);
			// 
			// btn_permanently_delete
			// 
			this->btn_permanently_delete->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Right));
			this->btn_permanently_delete->AutoSize = true;
			this->btn_permanently_delete->Location = System::Drawing::Point(784, 13);
			this->btn_permanently_delete->Name = L"btn_permanently_delete";
			this->btn_permanently_delete->Size = System::Drawing::Size(90, 26);
			this->btn_permanently_delete->TabIndex = 3;
			this->btn_permanently_delete->Text = L"Permanente";
			this->btn_permanently_delete->UseVisualStyleBackColor = true;
			this->btn_permanently_delete->Click += gcnew System::EventHandler(this, &MainWindow::btn_permanently_delete_Click);
			// 
			// panel_preview
			// 
			this->panel_preview->Anchor = static_cast<System::Windows::Forms::AnchorStyles>(((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Bottom)
				| System::Windows::Forms::AnchorStyles::Right));
			this->panel_preview->BackColor = System::Drawing::SystemColors::Window;
			this->panel_preview->Controls->Add(this->picture_preview);
			this->panel_preview->Controls->Add(this->video_preview);
			this->panel_preview->Controls->Add(this->text_preview);
			this->panel_preview->Controls->Add(this->pdf_preview);
			this->panel_preview->Location = System::Drawing::Point(880, 43);
			this->panel_preview->Name = L"panel_preview";
			this->panel_preview->Size = System::Drawing::Size(405, 462);
			this->panel_preview->TabIndex = 4;
			// 
			// picture_preview
			// 
			this->picture_preview->Dock = System::Windows::Forms::DockStyle::Fill;
			this->picture_preview->Location = System::Drawing::Point(0, 0);
			this->picture_preview->Name = L"picture_preview";
			this->picture_preview->Size = System::Drawing::Size(405, 462);
			this->picture_preview->SizeMode = System::Windows::Forms::PictureBoxSizeMode::Zoom;
			this->picture_preview->TabIndex = 1;
			this->picture_preview->TabStop = false;
			// 
			// video_preview
			// 
			this->video_preview->Dock = System::Windows::Forms::DockStyle::Fill;
			this->video_preview->Enabled = true;
			this->video_preview->Location = System::Drawing::Point(0, 0);
			this->video_preview->Name = L"video_preview";
			this->video_preview->OcxState = (cli::safe_cast<System::Windows::Forms::AxHost::State^>(resources->GetObject(L"video_preview.OcxState")));
			this->video_preview->Size = System::Drawing::Size(405, 462);
			this->video_preview->TabIndex = 0;
			// 
			// text_preview
			// 
			this->text_preview->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Bottom)
				| System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->text_preview->Location = System::Drawing::Point(3, -3);
			this->text_preview->Multiline = true;
			this->text_preview->Name = L"text_preview";
			this->text_preview->Size = System::Drawing::Size(402, 465);
			this->text_preview->TabIndex = 3;
			// 
			// pdf_preview
			// 
			this->pdf_preview->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Bottom)
				| System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->pdf_preview->Location = System::Drawing::Point(0, 0);
			this->pdf_preview->MinimumSize = System::Drawing::Size(20, 20);
			this->pdf_preview->Name = L"pdf_preview";
			this->pdf_preview->Size = System::Drawing::Size(405, 462);
			this->pdf_preview->TabIndex = 2;
			// 
			// treeview_files
			// 
			this->treeview_files->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Bottom)
				| System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->treeview_files->Location = System::Drawing::Point(13, 43);
			this->treeview_files->Name = L"treeview_files";
			this->treeview_files->Size = System::Drawing::Size(861, 462);
			this->treeview_files->TabIndex = 5;
			this->treeview_files->AfterSelect += gcnew System::Windows::Forms::TreeViewEventHandler(this, &MainWindow::treeview_files_AfterSelect);
			// 
			// progress_files
			// 
			this->progress_files->Anchor = static_cast<System::Windows::Forms::AnchorStyles>(((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->progress_files->Location = System::Drawing::Point(16, 547);
			this->progress_files->Name = L"progress_files";
			this->progress_files->Size = System::Drawing::Size(1269, 23);
			this->progress_files->TabIndex = 6;
			// 
			// label1
			// 
			this->label1->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Left));
			this->label1->AutoSize = true;
			this->label1->BackColor = System::Drawing::Color::Transparent;
			this->label1->Location = System::Drawing::Point(13, 522);
			this->label1->Name = L"label1";
			this->label1->Size = System::Drawing::Size(117, 16);
			this->label1->TabIndex = 7;
			this->label1->Text = L"Carga de archivos";
			this->label1->TextAlign = System::Drawing::ContentAlignment::TopCenter;
			// 
			// label2
			// 
			this->label2->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Right));
			this->label2->AutoSize = true;
			this->label2->Location = System::Drawing::Point(1141, 18);
			this->label2->Name = L"label2";
			this->label2->Size = System::Drawing::Size(144, 16);
			this->label2->TabIndex = 8;
			this->label2->Text = L"Vista previa de archivo";
			// 
			// label3
			// 
			this->label3->Anchor = static_cast<System::Windows::Forms::AnchorStyles>(((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->label3->AutoSize = true;
			this->label3->BackColor = System::Drawing::Color::Transparent;
			this->label3->Location = System::Drawing::Point(877, 522);
			this->label3->Name = L"label3";
			this->label3->Size = System::Drawing::Size(150, 16);
			this->label3->TabIndex = 9;
			this->label3->Text = L"Tamaño de duplicados:";
			// 
			// size
			// 
			this->size->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Left | System::Windows::Forms::AnchorStyles::Right));
			this->size->AutoSize = true;
			this->size->BackColor = System::Drawing::Color::Transparent;
			this->size->Location = System::Drawing::Point(1033, 522);
			this->size->Name = L"size";
			this->size->Size = System::Drawing::Size(14, 16);
			this->size->TabIndex = 10;
			this->size->Text = L"0";
			// 
			// label5
			// 
			this->label5->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Right));
			this->label5->AutoSize = true;
			this->label5->BackColor = System::Drawing::Color::Transparent;
			this->label5->Location = System::Drawing::Point(1119, 522);
			this->label5->Name = L"label5";
			this->label5->Size = System::Drawing::Size(132, 16);
			this->label5->TabIndex = 11;
			this->label5->Text = L"Archivos duplicados:";
			// 
			// quantity
			// 
			this->quantity->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Right));
			this->quantity->AutoSize = true;
			this->quantity->BackColor = System::Drawing::Color::Transparent;
			this->quantity->Location = System::Drawing::Point(1257, 522);
			this->quantity->Name = L"quantity";
			this->quantity->Size = System::Drawing::Size(14, 16);
			this->quantity->TabIndex = 12;
			this->quantity->Text = L"0";
			// 
			// label7
			// 
			this->label7->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Right));
			this->label7->AutoSize = true;
			this->label7->Location = System::Drawing::Point(444, 18);
			this->label7->Name = L"label7";
			this->label7->Size = System::Drawing::Size(79, 16);
			this->label7->TabIndex = 13;
			this->label7->Text = L"Seleccionar";
			// 
			// label8
			// 
			this->label8->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Right));
			this->label8->AutoSize = true;
			this->label8->Location = System::Drawing::Point(621, 18);
			this->label8->Name = L"label8";
			this->label8->Size = System::Drawing::Size(76, 16);
			this->label8->TabIndex = 14;
			this->label8->Text = L"Eliminación";
			// 
			// size_units
			// 
			this->size_units->Anchor = static_cast<System::Windows::Forms::AnchorStyles>(((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->size_units->AutoSize = true;
			this->size_units->BackColor = System::Drawing::Color::Transparent;
			this->size_units->Location = System::Drawing::Point(1062, 522);
			this->size_units->Margin = System::Windows::Forms::Padding(0, 0, 15, 0);
			this->size_units->Name = L"size_units";
			this->size_units->Size = System::Drawing::Size(16, 16);
			this->size_units->TabIndex = 15;
			this->size_units->Text = L"B";
			// 
			// scanWorker
			// 
			this->scanWorker->WorkerReportsProgress = true;
			this->scanWorker->DoWork += gcnew System::ComponentModel::DoWorkEventHandler(this, &MainWindow::scanWorker_DoWork);
			this->scanWorker->ProgressChanged += gcnew System::ComponentModel::ProgressChangedEventHandler(this, &MainWindow::scanWorker_ProgressChanged);
			this->scanWorker->RunWorkerCompleted += gcnew System::ComponentModel::RunWorkerCompletedEventHandler(this, &MainWindow::scanWorker_RunWorkerCompleted);
			// 
			// imageList
			// 
			this->imageList->ColorDepth = System::Windows::Forms::ColorDepth::Depth8Bit;
			this->imageList->ImageSize = System::Drawing::Size(16, 16);
			this->imageList->TransparentColor = System::Drawing::Color::Transparent;
			// 
			// MainWindow
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->BackColor = System::Drawing::SystemColors::Window;
			this->ClientSize = System::Drawing::Size(1297, 582);
			this->Controls->Add(this->size_units);
			this->Controls->Add(this->label8);
			this->Controls->Add(this->label7);
			this->Controls->Add(this->quantity);
			this->Controls->Add(this->label5);
			this->Controls->Add(this->size);
			this->Controls->Add(this->label3);
			this->Controls->Add(this->label2);
			this->Controls->Add(this->label1);
			this->Controls->Add(this->progress_files);
			this->Controls->Add(this->treeview_files);
			this->Controls->Add(this->panel_preview);
			this->Controls->Add(this->btn_permanently_delete);
			this->Controls->Add(this->btn_move_trash);
			this->Controls->Add(this->btn_select_duplicates);
			this->Controls->Add(this->btn_select_location);
			this->MinimumSize = System::Drawing::Size(800, 500);
			this->Name = L"MainWindow";
			this->ShowIcon = false;
			this->Text = L"MainWindow";
			this->Load += gcnew System::EventHandler(this, &MainWindow::MainWindow_Load);
			this->panel_preview->ResumeLayout(false);
			this->panel_preview->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->picture_preview))->EndInit();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->video_preview))->EndInit();
			this->ResumeLayout(false);
			this->PerformLayout();

		}
#pragma endregion
	private:
		// Métodos privados
		void InitializeTreeView(); // CAMBIADO
		void InitializeBackgroundWorker();
		String^ CalculateFileHash(String^ filePath);
		String^ FormatFileSize(long long bytes); // Con unidades
		String^ FormatFileSize(long long bytes, bool includeUnits);
		void AddGroupToTreeView(String^ hash, List<FileInfo^>^ files); // NUEVO
		void UpdateStats();
		void CollectCheckedNodes(TreeNodeCollection^ nodes, List<TreeNode^>^ result);
		void MoveFileToRecycleBin(String^ filePath);
		void DetermineOriginal(List<FileInfo^>^ files);
		// En el archivo .h
		void AddFileToTreeView(FileInfo^ fileInfo, bool isOriginal, TreeNode^ parentNode, long long groupDuplicateSize);
		void AddSingleFileToTreeView(FileInfo^ fileInfo);

		static int CompareByCreationTime(FileInfo^ x, FileInfo^ y);
		int SelectAllDuplicateNodes(TreeNodeCollection^ nodes); // NUEVO
		
	private: System::Void MainWindow_Load(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void btn_select_location_Click(System::Object^ sender, System::EventArgs^ e) {
		if (folderDialog->ShowDialog() == System::Windows::Forms::DialogResult::OK) {
			String^ selectedPath = folderDialog->SelectedPath;

			if (!scanWorker->IsBusy) {
				treeview_files->Nodes->Clear();
				duplicateFiles->Clear();
				totalDuplicateSize = 0;
				duplicateCount = 0;

				btn_select_location->Enabled = false;
				progress_files->Value = 0;
				progress_files->Visible = true;

				scanWorker->RunWorkerAsync(selectedPath);
			}
			else {
				MessageBox::Show("Ya hay un escaneo en progreso. Por favor espera.");
			}
		}
	}
	private: System::Void btn_select_duplicates_Click(System::Object^ sender, System::EventArgs^ e) {
		int selectedCount = SelectAllDuplicateNodes(treeview_files->Nodes);
		MessageBox::Show(String::Format("Se seleccionaron {0} archivos duplicados.", selectedCount));
	}
	private: System::Void btn_move_trash_Click(System::Object^ sender, System::EventArgs^ e) {
		List<TreeNode^>^ checkedNodes = gcnew List<TreeNode^>();
		CollectCheckedNodes(treeview_files->Nodes, checkedNodes);

		if (checkedNodes->Count == 0) {
			MessageBox::Show("Selecciona al menos un archivo para mover a la papelera.");
			return;
		}

		System::Windows::Forms::DialogResult result = MessageBox::Show(
			String::Format("¿Estás seguro de mover {0} archivo(s) a la papelera?", checkedNodes->Count),
			"Confirmar", MessageBoxButtons::YesNo, MessageBoxIcon::Question);

		if (result == System::Windows::Forms::DialogResult::Yes) {
			int movedCount = 0;
			List<TreeNode^>^ nodesToRemove = gcnew List<TreeNode^>();

			for each (TreeNode ^ node in checkedNodes) {
				try {
					FileInfo^ fileInfo = safe_cast<FileInfo^>(node->Tag);
					ClearPreviewIfSelected(fileInfo->FullPath);
					MoveFileToRecycleBin(fileInfo->FullPath);

					nodesToRemove->Add(node);

					if (!fileInfo->IsOriginal) {
						totalDuplicateSize -= fileInfo->Size;
						duplicateCount--;
					}

					movedCount++;
				}
				catch (Exception^ ex) {
					MessageBox::Show("Error al mover archivo: " + ex->Message);
				}
			}

			for each (TreeNode ^ node in nodesToRemove) {
				node->Remove();
			}

			UpdateStats();
			MessageBox::Show(String::Format("Se movieron {0} archivo(s) a la papelera.", movedCount));
		}
	}
	private: System::Void btn_permanently_delete_Click(System::Object^ sender, System::EventArgs^ e) {
		List<TreeNode^>^ checkedNodes = gcnew List<TreeNode^>();
		CollectCheckedNodes(treeview_files->Nodes, checkedNodes);

		if (checkedNodes->Count == 0) {
			MessageBox::Show("Selecciona al menos un archivo para eliminar permanentemente.");
			return;
		}

		System::Windows::Forms::DialogResult result = MessageBox::Show(
			String::Format("¿Estás seguro de ELIMINAR PERMANENTEMENTE {0} archivo(s)?\n\nEsta acción no se puede deshacer.", checkedNodes->Count),
			"ADVERTENCIA - Eliminación Permanente", MessageBoxButtons::YesNo, MessageBoxIcon::Warning);

		if (result == System::Windows::Forms::DialogResult::Yes) {
			System::Windows::Forms::DialogResult secondConfirm = MessageBox::Show(
				"ÚLTIMA ADVERTENCIA: Los archivos se eliminarán permanentemente y NO se podrán recuperar.\n\n¿Continuar?",
				"Confirmación Final", MessageBoxButtons::YesNo, MessageBoxIcon::Exclamation);

			if (secondConfirm == System::Windows::Forms::DialogResult::Yes) {
				int deletedCount = 0;
				List<TreeNode^>^ nodesToRemove = gcnew List<TreeNode^>();

				for each (TreeNode ^ node in checkedNodes) {
					try {
						FileInfo^ fileInfo = safe_cast<FileInfo^>(node->Tag);
						ClearPreviewIfSelected(fileInfo->FullPath);
						File::Delete(fileInfo->FullPath);

						nodesToRemove->Add(node);

						if (!fileInfo->IsOriginal) {
							totalDuplicateSize -= fileInfo->Size;
							duplicateCount--;
						}

						deletedCount++;
					}
					catch (Exception^ ex) {
						MessageBox::Show("Error al eliminar archivo: " + ex->Message);
					}
				}

				for each (TreeNode ^ node in nodesToRemove) {
					node->Remove();
				}

				UpdateStats();
				MessageBox::Show(String::Format("Se eliminaron permanentemente {0} archivo(s).", deletedCount));
			}
		}
	}
	private: System::Void treeview_files_AfterSelect(System::Object^ sender, System::Windows::Forms::TreeViewEventArgs^ e) {
		if (e->Node != nullptr && e->Node->Tag != nullptr) {
			FileInfo^ selectedFile = safe_cast<FileInfo^>(e->Node->Tag);
			MostrarVistaPrevia(selectedFile->FullPath);
		}
	}
	private: System::Void scanWorker_DoWork(System::Object^ sender, System::ComponentModel::DoWorkEventArgs^ e) {
		String^ rootPath = safe_cast<String^>(e->Argument);
		BackgroundWorker^ worker = safe_cast<BackgroundWorker^>(sender);

		try {
			Dictionary<long long, List<FileInfo^>^>^ sizeGroups = gcnew Dictionary<long long, List<FileInfo^>^>();

			array<String^>^ files = Directory::GetFiles(rootPath, "*", SearchOption::AllDirectories);
			int totalFiles = files->Length;
			int processedFiles = 0;

			for each (String ^ filePath in files) {
				if (worker->CancellationPending) {
					e->Cancel = true;
					return;
				}

				try {
					System::IO::FileInfo^ sysFileInfo = gcnew System::IO::FileInfo(filePath);

					FileInfo^ fileInfo = gcnew FileInfo();
					fileInfo->FullPath = filePath;
					fileInfo->Name = Path::GetFileName(filePath);
					fileInfo->Extension = Path::GetExtension(filePath)->ToLower();
					fileInfo->Size = sysFileInfo->Length;
					fileInfo->CreationTime = sysFileInfo->CreationTime;
					fileInfo->LastWriteTime = sysFileInfo->LastWriteTime;

					if (!sizeGroups->ContainsKey(fileInfo->Size)) {
						sizeGroups[fileInfo->Size] = gcnew List<FileInfo^>();
					}
					sizeGroups[fileInfo->Size]->Add(fileInfo);
				}
				catch (Exception^) {
					// Continuar con el siguiente archivo
				}

				processedFiles++;
				int progress = (processedFiles * 100) / totalFiles;
				worker->ReportProgress(progress);
			}

			Dictionary<String^, List<FileInfo^>^>^ groupedDuplicates = gcnew Dictionary<String^, List<FileInfo^>^>();

			for each (KeyValuePair<long long, List<FileInfo^>^> ^ sizeGroup in sizeGroups) {
				if (sizeGroup->Value->Count < 2) continue;

				Dictionary<String^, List<FileInfo^>^>^ hashGroups = gcnew Dictionary<String^, List<FileInfo^>^>();
				for each (FileInfo ^ fileInfo in sizeGroup->Value) {
					if (worker->CancellationPending) {
						e->Cancel = true;
						return;
					}

					fileInfo->Hash = CalculateFileHash(fileInfo->FullPath);
					if (fileInfo->Hash == nullptr) continue;

					if (!hashGroups->ContainsKey(fileInfo->Hash)) {
						hashGroups[fileInfo->Hash] = gcnew List<FileInfo^>();
					}
					hashGroups[fileInfo->Hash]->Add(fileInfo);
				}

				for each (KeyValuePair<String^, List<FileInfo^>^> ^ kvp in hashGroups) {
					if (kvp->Value->Count > 1) {
						DetermineOriginal(kvp->Value);
						groupedDuplicates[kvp->Key] = kvp->Value;
					}
				}
			}

			e->Result = groupedDuplicates;
		}
		catch (Exception^ ex) {
			e->Result = ex;
		}
	}
	private: System::Void scanWorker_ProgressChanged(System::Object^ sender, System::ComponentModel::ProgressChangedEventArgs^ e) {
		progress_files->Value = e->ProgressPercentage;
	}
	private: System::Void scanWorker_RunWorkerCompleted(System::Object^ sender, System::ComponentModel::RunWorkerCompletedEventArgs^ e) {
		btn_select_location->Enabled = true;
		progress_files->Value = 0;
		progress_files->Style = ProgressBarStyle::Continuous;

		if (e->Error != nullptr || dynamic_cast<Exception^>(e->Result)) {
			MessageBox::Show("Error durante el escaneo: " +
				(e->Error ? e->Error->Message : safe_cast<Exception^>(e->Result)->Message));
			return;
		}

		if (e->Cancelled) {
			MessageBox::Show("Escaneo cancelado");
			return;
		}

		Dictionary<String^, List<FileInfo^>^>^ groupedDuplicates = safe_cast<Dictionary<String^, List<FileInfo^>^>^>(e->Result);

		for each (KeyValuePair<String^, List<FileInfo^>^> ^ group in groupedDuplicates) {
			// VERIFICAR QUE LA LISTA NO ESTÉ VACÍA
			if (group->Value->Count > 0) {
				AddGroupToTreeView(group->Key, group->Value);

				totalDuplicateSize += (group->Value->Count - 1) * group->Value[0]->Size;
				duplicateCount += group->Value->Count - 1;
			}
		}

		UpdateStats();
		MessageBox::Show(String::Format("Escaneo completado. Se encontraron {0} archivos duplicados.", duplicateCount));
	}
};
}
