#include "consolerun.h"
#include <kumir2-libs/extensionsystem/pluginmanager.h>
#include <kumir2/actorinterface.h>
#include <kumir2-libs/stdlib/kqstring.hpp>
#include "util.h"

#include <QWidget>
#include <QMap>
#include <QApplication>

namespace KumirCodeRun
{
namespace Console
{

static QMap<Shared::ActorInterface *, QWidget *> ACTOR_WINDOWS;

VM::ExternalModuleLoadFunctor::NamesList
ExternalModuleLoadFunctor::operator()(
	const std::string &moduleAsciiName,
	const Kumir::String &moduleLocalizedName,
	Kumir::String *error
) {
	std::string moduleCanonicalFileName;
	bool forceUpper = true;
	for (int i = 0; i < (int)moduleAsciiName.size(); i++) {
		char ch = moduleAsciiName[i];
		QChar qch(ch);
		if (forceUpper) {
			forceUpper = false;
			qch = qch.toUpper();
			ch = qch.toLatin1();
		}
		if (ch != ' ') {
			moduleCanonicalFileName.push_back(ch);
		} else {
			forceUpper = true;
		}
	}

	Shared::ActorInterface *actor = Util::findActor(moduleAsciiName);

	if (!actor) {
		QString localError = ExtensionSystem::PluginManager::instance() ->
			loadExtraModule(moduleCanonicalFileName);
		if (localError.length() > 0) {
			QString qModuleName = Kumir::fromKString(moduleLocalizedName);
			QString qe = QString::fromUtf8(
				"Ошибка загрузки исполнителя %1: %2"
			).arg(qModuleName).arg(localError);
			Kumir::String errorMessage = Kumir::toKString(qe);
			if (error) {
				error->assign(errorMessage);
			}
			return NamesList();
		}
		actor = Util::findActor(moduleAsciiName);
	}

	if (! actor) {
		QString qModuleName = Kumir::fromKString(moduleLocalizedName);
		QString qFileName = QString::fromStdString(moduleCanonicalFileName);
#if defined(Q_OS_WIN32)
		qFileName += ".dll";
#elif defined(Q_OS_MACX)
		qFileName = "lib" + qFileName + ".dylib";
#else
		qFileName = "lib" + qFileName + ".so";
#endif
		QString qe = QString::fromUtf8(
			"Ошибка загрузки исполнителя %1: "
			"модуль %2 не содежит данного исполнителя"
		).arg(qModuleName).arg(qFileName);
		Kumir::String errorMessage = Kumir::toKString(qe);
		if (error) {
			error->assign(errorMessage);
			return NamesList();
		}
	}

	NamesList namesList;
	if (actor) { /* must check in case of exceptions disabled */
		foreach (const Shared::ActorInterface::Function &function, actor->functionList()) {
			namesList.push_back(std::string(function.asciiName.constData()));
		}
	}

	bool gui = (qobject_cast<QApplication*>(qApp) != 0);

	if (actor && gui && actor->mainWidget()) {
		if (!ACTOR_WINDOWS.contains(actor)) {
			ACTOR_WINDOWS[actor] = actor->mainWidget();
		}
	}

	return namesList;
}


void ExternalModuleResetFunctor::operator()(
	const std::string &moduleAsciiName,
	const Kumir::String &moduleLocalizedName,
	Kumir::String *error
) {

	Shared::ActorInterface *actor = Util::findActor(moduleAsciiName);

	if (actor) {
		actor->reset();
		if (callFunctor_) {
			callFunctor_->checkForActorConnected(moduleAsciiName);
		}
		if (ACTOR_WINDOWS.contains(actor)) {
			QWidget *actorWindow = ACTOR_WINDOWS[actor];
			actorWindow->setVisible(true);
		}
	} else {
		QString qModuleName = Kumir::fromKString(moduleLocalizedName);
		QString qe = QString::fromUtf8(
			"Ошибка инициализации исполнителя: нет исполнителя "
			"с именем %1"
		).arg(qModuleName);
		Kumir::String errorMessage = Kumir::toKString(qe);
		if (error) {
			error->assign(errorMessage);
		}
	}
}

} // namespace Console
} // namespace KumirCodeRun
