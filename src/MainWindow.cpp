#include "MainWindow.h"

#include "Constants.h"
#include "ProjectEditor.h"
#include "ProjectItem.h"
#include "ProjectReplicantView.h"

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <NodeMonitor.h>
#include <OS.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <StringView.h>
#include <TextControl.h>

#include <algorithm>
#include <ctime>
#include <cstring>

namespace {
constexpr uint32 kMsgSearchProjects = 'srch';
constexpr uint32 kMsgClearSearch = 'clsr';

BButton* MakeClearSearchButton() {
	BButton* button = new BButton("clear_search", nullptr, new BMessage(kMsgClearSearch));
	button->SetExplicitMinSize(BSize(40, 32));
	button->SetToolTip("Clear search");
	BBitmap icon(BRect(0, 0, 17, 17), B_RGBA32);
	if (icon.InitCheck() == B_OK) {
		const rgb_color colour = ui_color(B_CONTROL_TEXT_COLOR);
		auto* bits = static_cast<uint8*>(icon.Bits());
		std::memset(bits, 0, icon.BitsLength());
		for (int y = 0; y < 18; ++y) {
			for (int x = 0; x < 18; ++x) {
				const bool handle = y >= 1 && y <= 2 && x >= 6 && x <= 11;
				const bool lid = y >= 3 && y <= 4 && x >= 1 && x <= 16;
				const bool bin = y >= 6 && y <= 16 && x >= 3 && x <= 14
					&& (y >= 15 || x <= 4 || x >= 13 || x == 7 || x == 10);
				if (handle || lid || bin) {
					uint8* pixel = bits + y * icon.BytesPerRow() + x * 4;
					pixel[0] = colour.blue;
					pixel[1] = colour.green;
					pixel[2] = colour.red;
					pixel[3] = 255;
				}
			}
		}
		if (button->SetIcon(&icon, 0) == B_OK)
			return button;
	}
	button->SetLabel("Clear");
	return button;
}
//---------------------------------------------------------------------------------------------------------------------------------//


enum : uint32 {
	kSmallReplicant = 'rpsm',
	kMediumReplicant = 'rpmd',
	kLargeReplicant = 'rplg'
};

enum : int32 {
	kFilterAll = 0,
	kFilterUnfinished,
	kFilterFinished,
	kFilterToday,
	kFilterNewest,
	kFilterOldest
};

constexpr int64 kMonthUsecs = 30LL * 24 * 60 * 60 * 1000000;

int64 StartOfToday() {
	time_t now = time(nullptr);
	struct tm localTime;
	if (localtime_r(&now, &localTime) == nullptr)
		return 0;
	localTime.tm_hour = 0;
	localTime.tm_min = 0;
	localTime.tm_sec = 0;
	time_t start = mktime(&localTime);
	return start == static_cast<time_t>(-1) ? 0 : static_cast<int64>(start) * 1000000;
}
//---------------------------------------------------------------------------------------------------------------------------------//

class ProjectListView : public BListView {
    public:
        ProjectListView();
        void MouseDown(BPoint where) override;
    };

ProjectListView::ProjectListView() : BListView("projects", B_SINGLE_SELECTION_LIST) {
}
//---------------------------------------------------------------------------------------------------------------------------------//


void ProjectListView::MouseDown(BPoint where) {
	int32 buttons = 0;
	if (Window() != nullptr && Window()->CurrentMessage() != nullptr)
		Window()->CurrentMessage()->FindInt32("buttons", &buttons);
	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		int32 index = IndexOf(where);
		if (index >= 0) {
			Select(index);
			BMessage message(kMsgProjectContextMenu);
			message.AddPoint("where", ConvertToScreen(where));
			BMessenger(Window()).SendMessage(&message);
		}
		return;
	}
	BListView::MouseDown(where);
}
//---------------------------------------------------------------------------------------------------------------------------------//

BMenuItem* FilterItem(const char* label, int32 filter) {
	BMessage* message = new BMessage(kMsgFilterProjects);
	message->AddInt32("filter", filter);
	return new BMenuItem(label, message);
}
//---------------------------------------------------------------------------------------------------------------------------------//
}

MainWindow::MainWindow(ProjectStore& store, Settings& settings)
	: BWindow(BRect(0, 0, 620, 460), kAppTitle, B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS), fStore(store), fSettings(settings), fWatching(false),
		fEmptyStateInitialised(false), fShowingEmpty(false), fFilter(kFilterAll) {
	fList = new ProjectListView();
	fList->SetInvocationMessage(new BMessage(kMsgEditProject));
	fEmpty = new BStringView("empty", "No Projects Yet. Choose New to Begin.");
	fEmpty->SetAlignment(B_ALIGN_CENTER);
	BButton* add = new BButton("New", new BMessage(kMsgNewProject));
	fReplicant = new BButton("Replicant" B_UTF8_ELLIPSIS,
		new BMessage(kMsgShowReplicant));
	BPopUpMenu* filterMenu = new BPopUpMenu("project filter");
	filterMenu->SetRadioMode(true);
	filterMenu->SetLabelFromMarked(true);
	filterMenu->AddItem(FilterItem("All", kFilterAll));
	filterMenu->AddItem(FilterItem("Unfinished", kFilterUnfinished));
	filterMenu->AddItem(FilterItem("Finished", kFilterFinished));
	filterMenu->AddSeparatorItem();
	filterMenu->AddItem(FilterItem("Today", kFilterToday));
	filterMenu->AddItem(FilterItem("Newest", kFilterNewest));
	filterMenu->AddItem(FilterItem("Oldest", kFilterOldest));
	filterMenu->ItemAt(0)->SetMarked(true);
	filterMenu->SetTargetForItems(this);
	BMenuField* filterField = new BMenuField("Filter:", filterMenu);
	fSearch = new BTextControl("project_search", "Search:", "", nullptr);
	fSearch->SetModificationMessage(new BMessage(kMsgSearchProjects));
	fSearch->SetTarget(this);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGroup(B_HORIZONTAL)
			.Add(new BStringView("heading", "Projects"))
			.AddGlue()
			.Add(filterField)
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fSearch, 1)
			.Add(MakeClearSearchButton())
		.End()
		.Add(fEmpty)
		.Add(new BScrollView("project_scroll", fList, 0, false, true), 1)
		.AddGroup(B_HORIZONTAL)
			.Add(add)
			.AddGlue()
			.Add(fReplicant)
		.End();
	SetSizeLimits(430, B_SIZE_UNLIMITED, 280, B_SIZE_UNLIMITED);
	CenterOnScreen();
	BEntry directoryEntry(fStore.DirectoryPath().Path());
	if (directoryEntry.GetNodeRef(&fWatchedDirectory) == B_OK
		&& watch_node(&fWatchedDirectory, B_WATCH_DIRECTORY, BMessenger(this)) == B_OK) {
		fWatching = true;
	}
	Reload();
}
//---------------------------------------------------------------------------------------------------------------------------------//


MainWindow::~MainWindow() {
	if (fWatching)
		watch_node(&fWatchedDirectory, B_STOP_WATCHING, BMessenger(this));
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::Reload() {
	status_t status = fStore.LoadAll(fAllProjects);
	if (status != B_OK) {
		BString message("michi could not read its Project Folder: ");
		message << strerror(status);
		(new BAlert("michi", message.String(), "OK"))->Go();
	}
	_RefreshProjectList();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::_RefreshProjectList() {
	while (BListItem* item = fList->RemoveItem(int32(0)))
		delete item;
	fProjects.clear();
	BString query(fSearch->Text());
	query.Trim();
	for (const Project& project : fAllProjects) {
		if (_MatchesFilter(project)
			&& (query.IsEmpty() || project.name.IFindFirst(query.String()) >= 0)) {
			fProjects.push_back(project);
		}
	}
	fEmpty->SetText(!fAllProjects.empty()
		? "No Matching Projects."
		: "No Projects Yet. Choose New to Begin.");
	auto less = [this](const Project& a, const Project& b) {
		int64 left = fSettings.sortField == SortField::Created ? a.created : a.modified;
		int64 right = fSettings.sortField == SortField::Created ? b.created : b.modified;
		if (left == right)
			return a.name.ICompare(b.name) < 0;
		return fSettings.ascending ? left < right : left > right;
	};
	std::stable_sort(fProjects.begin(), fProjects.end(), less);
	for (const Project& project : fProjects)
		fList->AddItem(new ProjectItem(project));
	_UpdateEmptyState();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::MessageReceived(BMessage* message) {
	switch (message->what) {
		case B_NODE_MONITOR: Reload(); break;
		case kMsgNewProject: _OpenEditor(nullptr); break;
		case kMsgEditProject: {
			Project* project = _SelectedProject();
			if (project != nullptr)
				_OpenEditor(project);
			break;
		}
		case kMsgDeleteProject: _DeleteSelected(); break;
		case kMsgProjectContextMenu: {
			BPoint where;
			if (message->FindPoint("where", &where) == B_OK)
				_ShowProjectMenu(where);
			break;
		}
		case kMsgShowReplicant: _ShowReplicantMenu(); break;
		case kMsgFilterProjects:
			if (message->FindInt32("filter", &fFilter) == B_OK)
				_RefreshProjectList();
			break;
		case kMsgSearchProjects: _RefreshProjectList(); break;
		case kMsgClearSearch:
			fSearch->SetText("");
			fSearch->MakeFocus();
			_RefreshProjectList();
			break;
		case kMsgProjectsChanged:
		case kMsgSettingsChanged: Reload(); break;
		default: BWindow::MessageReceived(message); break;
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::_ShowProjectMenu(BPoint where) {
	BPopUpMenu* menu = new BPopUpMenu("project actions", false, false);
	menu->AddItem(new BMenuItem("Edit", new BMessage(kMsgEditProject)));
	menu->AddItem(new BMenuItem("Delete" B_UTF8_ELLIPSIS,
		new BMessage(kMsgDeleteProject)));
	BMenuItem* selected = menu->Go(where, false, true);
	uint32 what = selected != nullptr && selected->Message() != nullptr
		? selected->Message()->what : 0;
	delete menu;
	if (what == kMsgEditProject) {
		Project* project = _SelectedProject();
		if (project != nullptr)
			_OpenEditor(project);
	} else if (what == kMsgDeleteProject) {
		_DeleteSelected();
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::_ShowReplicant(float width, float height) {
	BWindow* window = new BWindow(BRect(0, 0, width, height), kReplicantWindowTitle,
		B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_CLOSE_ON_ESCAPE);
	window->AddChild(new ProjectReplicantView(window->Bounds()));
	window->CenterOnScreen();
	window->Show();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::_ShowReplicantMenu() {
	BPopUpMenu* menu = new BPopUpMenu("replicant size", false, false);
	menu->AddItem(new BMenuItem("Small — 2 projects", new BMessage(kSmallReplicant)));
	menu->AddItem(new BMenuItem("Medium — 5 projects", new BMessage(kMediumReplicant)));
	menu->AddItem(new BMenuItem("Large", new BMessage(kLargeReplicant)));
	BPoint where = fReplicant->ConvertToScreen(BPoint(0, fReplicant->Bounds().top));
	BMenuItem* selected = menu->Go(where, false, true);
	uint32 what = selected != nullptr && selected->Message() != nullptr
		? selected->Message()->what : 0;
	delete menu;
	if (what == kSmallReplicant)
		_ShowReplicant(300, 150);
	else if (what == kMediumReplicant)
		_ShowReplicant(320, 270);
	else if (what == kLargeReplicant)
		_ShowReplicant(340, 420);
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool MainWindow::_MatchesFilter(const Project& project) const {
	switch (fFilter) {
		case kFilterUnfinished: return project.progress < 100;
		case kFilterFinished: return project.progress == 100;
		case kFilterToday: return project.modified >= StartOfToday();
		case kFilterNewest: return project.modified >= real_time_clock_usecs() - kMonthUsecs;
		case kFilterOldest: return project.modified < real_time_clock_usecs() - kMonthUsecs;
		default: return true;
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


Project* MainWindow::_SelectedProject() {
	int32 index = fList->CurrentSelection();
	return index >= 0 && index < static_cast<int32>(fProjects.size())
		? &fProjects[static_cast<size_t>(index)] : nullptr;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::_OpenEditor(const Project* project) {
	(new ProjectEditor(project, fSettings.defaultColor, BMessenger(be_app)))->Show();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::_DeleteSelected() {
	Project* project = _SelectedProject();
	if (project == nullptr)
		return;
	BString prompt;
	prompt.SetToFormat("Move ‘%s’ to Trash?", project->name.String());
	BAlert* alert = new BAlert("Delete Project", prompt.String(), "Cancel", "Move to Trash",
		nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	if (alert->Go() != 1)
		return;
	status_t status = fStore.MoveToTrash(*project);
	if (status != B_OK) {
		BString error("Could not move the project to Trash: ");
		error << strerror(status);
		(new BAlert("michi", error.String(), "OK"))->Go();
	}
	Reload();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void MainWindow::_UpdateEmptyState() {
	bool empty = fProjects.empty();
	if (fEmptyStateInitialised && empty == fShowingEmpty)
		return;

	if (empty) {
		if (fEmptyStateInitialised)
			fEmpty->Show();
		fList->Hide();
	} else {
		fEmpty->Hide();
		if (fEmptyStateInitialised)
			fList->Show();
	}
	fShowingEmpty = empty;
	fEmptyStateInitialised = true;
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool MainWindow::QuitRequested() {
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}
//---------------------------------------------------------------------------------------------------------------------------------//
