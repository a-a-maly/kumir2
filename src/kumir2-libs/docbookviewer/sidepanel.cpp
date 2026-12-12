#include "sidepanel.h"
#include "ui_sidepanel.h"

#include "docbookfactory.h"

namespace DocBookViewer
{

SidePanel::SidePanel(QWidget *parent) :
	QWidget(parent),
	ui(new Ui::SidePanel)
{
	ui->setupUi(this);
	// Fix Qt translator bug: not all UI elements translated
	ui->label->setText(tr("Filter:"));
	ui->label_2->setText(tr("Filter:"));
	ui->label_3->setText(tr("Filter:"));
	ui->label_4->setText(tr("Filter:"));

	ui->sectionSelector->addItem(tr("Contents"));
	ui->sectionSelector->addItem(tr("Algorithms"));
	ui->sectionSelector->addItem(tr("Examples"));
	ui->sectionSelector->addItem(tr("Tables"));
	ui->sectionSelector->setCurrentIndex(0);
	ui->stackedWidget->setCurrentIndex(0);

	connect(ui->sectionSelector, SIGNAL(currentIndexChanged(int)),
		ui->stackedWidget, SLOT(setCurrentIndex(int)));

	static const QList<QTreeWidget *> treeWidgets = QList<QTreeWidget *>()
		<< ui->contentsNavigator << ui->algorithmsNavigator
		<< ui->examplesNavigator << ui->tablesNavigator;

	static const QList<QLineEdit *> lineEdits = QList<QLineEdit *>()
		<< ui->searchContents << ui->searchAlgorithms
		<< ui->searchExamples << ui->searchTables;

	foreach (QTreeWidget *widget, treeWidgets) {
		connect(widget, SIGNAL(itemClicked(QTreeWidgetItem *, int)),
			this, SLOT(selectTreeWidgetItem(QTreeWidgetItem *)));
	}

	foreach (QLineEdit *lineEdit, lineEdits) {
		connect(lineEdit, SIGNAL(textChanged(QString)),
			this, SLOT(doFilter(QString)));
	}

}

void SidePanel::addDocument(Document document, bool bookSetItemsAsTopLevel)
{
	QList<ModelPtr> topLevelItems;
	if (document.root_) {
		if (document.root_->modelType() == Set && bookSetItemsAsTopLevel) {
			topLevelItems = document.root_->children();
		} else {
			topLevelItems.append(document.root_);
		}
		loadedDocuments_.append(document);
	}
	topLevelItems_ += topLevelItems;
	for (int i = 0; i < topLevelItems.size(); i++) {
		ModelPtr model = topLevelItems[i];
		QTreeWidgetItem *item =
			new QTreeWidgetItem(ui->contentsNavigator);
		ui->contentsNavigator->addTopLevelItem(item);
		item->setText(0, model->titleAbbrev());
		item->setToolTip(0, model->titleAbbrev() == model->title()
			? model->subtitle()
			: model->title()
		);
		createNavigationItems(item, model);
		createListOfExamples(model);
		createListOfTables(model);
		createListOfAlgorithms(model);
		createIndex(model);
		modelsOfItems_[item] = model;
		itemsOfModels_[model] = item;
	}
}


void SidePanel::saveState(ExtensionSystem::SettingsPtr settings, const QString &prefix)
{
	QString shown;
	switch (ui->sectionSelector->currentIndex()) {
	case 1: shown = "Algorithms"; break;
	case 2: shown = "Examples"; break;
	case 3: shown = "Tables"; break;
	default: shown = "Contents"; break;
	}
	settings->setValue(prefix + "/ShowMode", shown);
}

void SidePanel::restoreState(ExtensionSystem::SettingsPtr settings, const QString &prefix)
{
	const QString shown = settings->value(prefix + "/ShowMode").toString().toLower();
	int index = 0;
	if (shown == "algorithms") {
		index = 1;
	} else if (shown == "examples") {
		index = 2;
	} else if (shown == "tables") {
		index = 3;
	}
	ui->sectionSelector->setCurrentIndex(index);
	ui->stackedWidget->setCurrentIndex(index);
}

void SidePanel::selectItem(ModelPtr itemModel)
{
	selectItem(itemModel, QString());
}

void SidePanel::selectItem(ModelPtr itemModel, const QString &searchText)
{
	const QList<ModelPtr> keys = itemsOfModels_.keys();
	for (int i = 0; i < keys.size(); i++) {
		ModelPtr model = keys[i];
		if (model == itemModel) {
			QList<QTreeWidgetItem *> selection =
				ui->contentsNavigator->selectedItems() +
				ui->examplesNavigator->selectedItems() +
				ui->algorithmsNavigator->selectedItems() +
				ui->tablesNavigator->selectedItems();
			foreach (QTreeWidgetItem *item, selection) {
				item->setSelected(false);
			}
			QTreeWidgetItem *item = itemsOfModels_[model];
			item->setSelected(true);
			item->treeWidget()->scrollToItem(item);
			if (item->treeWidget() == ui->contentsNavigator) {
//                ui->tables->setChecked(false);
				ui->sectionSelector->setCurrentIndex(0);
				if (searchText.length() > 0) {
					ui->searchContents->setText(searchText);
				}
			} else if (item->treeWidget() == ui->examplesNavigator) {
//                ui->tables->setChecked(false);
				ui->sectionSelector->setCurrentIndex(2);
				if (searchText.length() > 0) {
					ui->searchExamples->setText(searchText);
				}
			} else if (item->treeWidget() == ui->tablesNavigator) {
//                ui->tables->setChecked(true);
				ui->sectionSelector->setCurrentIndex(3);
				if (searchText.length() > 0) {
					ui->searchTables->setText(searchText);
				}
			} else if (item->treeWidget() == ui->algorithmsNavigator) {
//                ui->tables->setChecked(false);
				ui->sectionSelector->setCurrentIndex(1);
				if (searchText.length() > 0) {
					ui->searchAlgorithms->setText(searchText);
				}
			}
		}
	}
}

void SidePanel::clearNavigationFilters()
{
	ui->searchAlgorithms->setText("");
	ui->searchContents->setText("");
	ui->searchTables->setText("");
	ui->searchExamples->setText("");
}

void SidePanel::focusToSearchLine()
{
	QObjectList childs = ui->stackedWidget->currentWidget()->children();
	foreach (QObject *child, childs) {
		if ("QLineEdit" == QByteArray(child->metaObject()->className())) {
			qobject_cast<QWidget *>(child)->setFocus();
			break;
		}
	}
}

void SidePanel::createNavigationItems(QTreeWidgetItem *item,
	ModelPtr model)
{
	for (int i = 0; i < model->children().size(); i++) {
		ModelPtr child = model->children()[i];
		if (child->isSectioningNode()) {
			QTreeWidgetItem *childItem = new QTreeWidgetItem(item);
			childItem->setText(0, child->titleAbbrev());
			childItem->setToolTip(0, child->titleAbbrev() == child->title()
				? child->subtitle()
				: child->title());
			modelsOfItems_[childItem] = child;
			itemsOfModels_[child] = childItem;
			createNavigationItems(childItem, child);
			item->addChild(childItem);
			const ModelType type = child->modelType();
			item->setExpanded(type == Book);
		}
	}
}

void SidePanel::createListOfExamples(ModelPtr root)
{
	ModelPtr listOfExamples = DocBookFactory::createListOfEntries(
			root,
			ListOfExamples,
			Example
		);
	if (listOfExamples) {
		QTreeWidgetItem *topLevelItem =
			new QTreeWidgetItem(ui->examplesNavigator);
		topLevelItem->setText(0, listOfExamples->titleAbbrev());
		topLevelItem->setToolTip(0, tr("List of examples in \"%1\"")
			.arg(listOfExamples->title()));
		ui->examplesNavigator->addTopLevelItem(topLevelItem);
		itemsOfModels_[listOfExamples] = topLevelItem;
		modelsOfItems_[topLevelItem] = listOfExamples;
		foreach (ModelPtr example, listOfExamples->children()) {
			QTreeWidgetItem *item = new QTreeWidgetItem(topLevelItem);
			item->setText(0, example->title());
			item->setToolTip(0, example->subtitle());
			modelsOfItems_[item] = example;
			itemsOfModels_[example] = item;
			topLevelItem->addChild(item);
			topLevelItem->setExpanded(true);
		}
	}
}

void SidePanel::createListOfTables(ModelPtr root)
{
	ModelPtr listOfTables = DocBookFactory::createListOfEntries(
			root,
			ListOfTables,
			Table
		);
	if (listOfTables) {
		QTreeWidgetItem *topLevelItem =
			new QTreeWidgetItem(ui->tablesNavigator);
		topLevelItem->setText(0, listOfTables->titleAbbrev());
		topLevelItem->setToolTip(0, tr("List of tables in \"%1\"")
			.arg(listOfTables->title()));
		ui->tablesNavigator->addTopLevelItem(topLevelItem);
		itemsOfModels_[listOfTables] = topLevelItem;
		modelsOfItems_[topLevelItem] = listOfTables;
		foreach (ModelPtr table, listOfTables->children()) {
			QTreeWidgetItem *item = new QTreeWidgetItem(topLevelItem);
			item->setText(0, table->title());
			item->setToolTip(0, table->subtitle());
			modelsOfItems_[item] = table;
			itemsOfModels_[table] = item;
			topLevelItem->addChild(item);
			topLevelItem->setExpanded(true);
		}
	}
}

void SidePanel::createListOfAlgorithms(ModelPtr root)
{
	QMap<QString, ModelPtr> modules;
	static const QString stdlibName = tr("Standard Library functions");
	for (int i = 0; i < ui->algorithmsNavigator->topLevelItemCount(); i++) {
		QString key;
		QTreeWidgetItem *topLevelItem = ui->algorithmsNavigator->topLevelItem(i);
		if (topLevelItem->text(0) != stdlibName) {
			key = topLevelItem->text(0);
		}
		ModelPtr topLevelModel = modelsOfItems_[topLevelItem];
		modules[key] = topLevelModel;
	}

	DocBookFactory::updateListOfAlgorithms(root, modules);

	foreach (const QString &key, modules.keys()) {
		ModelPtr module = modules[key];
		QTreeWidgetItem *moduleItem = nullptr;
		if (itemsOfModels_.contains(module)) {
			moduleItem = itemsOfModels_[module];
		} else {
			moduleItem = new QTreeWidgetItem(ui->algorithmsNavigator);
			moduleItem->setText(0, key.isEmpty() ? stdlibName : key);
			moduleItem->setExpanded(true);
			ui->algorithmsNavigator->addTopLevelItem(moduleItem);
			itemsOfModels_[module] = moduleItem;
			modelsOfItems_[moduleItem] = module;
		}

		foreach (ModelPtr algorithm, module->children()) {
			if (!itemsOfModels_.contains(algorithm)) {
				QTreeWidgetItem *algItem = new QTreeWidgetItem(moduleItem);
				moduleItem->addChild(algItem);
				itemsOfModels_[algorithm] = algItem;
				modelsOfItems_[algItem] = algorithm;
				algItem->setText(0, algorithm->title());
				FunctionName fn(key, algorithm->title());
				functionsIndex_[fn] = algorithm;
			}
		}
	}
}

void SidePanel::createIndex(ModelPtr root)
{
	DocBookFactory::updateListOfKeywords(root, keywordsIndex_);
}

ModelPtr SidePanel::findApiFunction(const QString &name) const
{
	foreach (const FunctionName &fn, functionsIndex_.keys()) {
		if (fn.second == name) {
			return functionsIndex_[fn];
		}
	}
	return ModelPtr();
}

ModelPtr SidePanel::findApiFunction(const QString &package, const QString &function) const
{
	if (functionsIndex_.contains(FunctionName(package, function))) {
		return functionsIndex_[FunctionName(package, function)];
	} else {
		return ModelPtr();
	}
}

ModelPtr SidePanel::findKeywordTopic(const QString &index) const
{
	if (keywordsIndex_.contains(index)) {
		return keywordsIndex_[index];
	} else {
		return ModelPtr();
	}
}

void SidePanel::selectTreeWidgetItem(QTreeWidgetItem *item)
{
	if (!item || !modelsOfItems_.contains(item)) {
		return;
	}
	ModelPtr model = modelsOfItems_[item];
	emit itemPicked(model);
}


void SidePanel::doFilter(const QString &text)
{
	static const QList<QTreeWidget *> treeWidgets = QList<QTreeWidget *>()
		<< ui->contentsNavigator << ui->algorithmsNavigator
		<< ui->examplesNavigator << ui->tablesNavigator;

	static const QList<QLineEdit *> lineEdits = QList<QLineEdit *>()
		<< ui->searchContents << ui->searchAlgorithms
		<< ui->searchExamples << ui->searchTables;

	QLineEdit *who = qobject_cast<QLineEdit *>(sender());
	int index = lineEdits.indexOf(who);

	QTreeWidget *tree = treeWidgets.at(index);

	QSet<QTreeWidgetItem *> allItems = findFilteredItems("", tree, nullptr);

	QSet<QTreeWidgetItem *> matchedItems = findFilteredItems(text.simplified(), tree, nullptr);

	QSet<QTreeWidgetItem *> unmatchedItems = allItems - matchedItems;

	foreach (QTreeWidgetItem *item, unmatchedItems) {
		item->setHidden(true);
	}

	foreach (QTreeWidgetItem *item, matchedItems) {
		item->setHidden(false);
		QTreeWidgetItem *p = item->parent();
		while (p) {
			p->setHidden(false);
			p = p->parent();
		}
	}

}

QSet<QTreeWidgetItem *>
SidePanel::findFilteredItems(const QString &text,
	QTreeWidget *tree,
	QTreeWidgetItem *root)
{
	Q_ASSERT(tree || root);
	QSet<QTreeWidgetItem *> result;
	QList<QTreeWidgetItem *> topLevelChilds;
	if (tree) {
		for (int i = 0; i < tree->topLevelItemCount(); i++) {
			topLevelChilds << tree->topLevelItem(i);
		}
	} else {
		for (int i = 0; i < root->childCount(); i++) {
			topLevelChilds << root->child(i);
		}
	}
	foreach (QTreeWidgetItem *item, topLevelChilds) {
		if (item->text(0).contains(text, Qt::CaseInsensitive)) {
			result.insert(item);
		}
		result += findFilteredItems(text, nullptr, item);
	}
	return result;
}

SidePanel::~SidePanel()
{
	delete ui;
}

QList<ModelPtr> SidePanel::loadedDocuments() const
{
	return topLevelItems_;
}

} // namespace DocBookViewer
