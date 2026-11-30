#ifndef KUMIRCODERUN_RUN_H
#define KUMIRCODERUN_RUN_H

#define DO_NOT_DECLARE_STATIC
#include <kumir2-libs/vm/vm.hpp>
#include <kumir2-libs/vm/vm_tableelem.hpp>
//#include <kumir2-libs/vm/vm_abstract_handlers.h>
#include <kumir2/runinterface.h>
//#include "kumvariablesmodel.h"
#include <QMutex>
#include <QThread>
#include <QVariantList>
#include <memory>

namespace KumirCodeRun
{

namespace Gui {
class SimulatedInputBuffer;
class SimulatedOutputBuffer;
}
class KumVariablesModel;

typedef QPair<quint8, quint32> BreakpointLocation;

struct BreakpointData {
	bool enabled;
	quint32 ignoreCount;
	quint32 hitCount;
};

class Mutex: public VM::CriticalSectionLocker
{
public:
	inline Mutex()
	{
		m = new QMutex;
	}
	inline void lock()
	{
		m->lock();
	}
	inline void unlock()
	{
		m->unlock();
	}
	inline void reset()
	{
		m->tryLock();
		m->unlock();
	}

	inline ~Mutex()
	{
		delete m;
	}

private:
	QMutex *m;
};

class Run :
	public QThread,
	public VM::DebuggingInteractionHandler
{
	Q_OBJECT

public:
	explicit Run(QObject *parent);
	std::shared_ptr<VM::KumirVM> vm;
	bool programLoaded;

	bool stopped() const
	{
		return stoppingFlag_;
	}

	bool mustStop() const;
	bool isTestingRun() const;

	bool supportBreakpoints() const
	{
		return supportBreakpoints_;
	}

	void setSupportBreakpoints(bool v)
	{
		supportBreakpoints_ = v;
	}

	// VM Access methods
	int effectiveLineNo() const;

	bool loadProgramFromBinaryBuffer(
		Bytecode::stream_t &stream,
		const Kumir::String &filename
	);

	void setProgramDirectory(const QString &dirName)
	{
		vm->setProgramDirectory(dirName.toStdWString());
	}

	QString error() const;
	bool hasTestingAlgorithm() const;

	void setEntryPointToMain();
	void setEntryPointToTest();
	bool hasMoreInstructions() const;
	void reset();
	void evaluateNextInstruction();
	bool canStepOut() const;

	Shared::RunInterface::RunMode currentRunMode() const
	{
		return _runMode ;
	}

	QVariant valueStackTopItem() const;
	QAbstractItemModel *variablesModel() const;

public slots:
	void lockVMMutex();
	void unlockVMMutex();
	void stop();
	void runStepOver();
	void runStepIn();
	void runToEnd();
	void runBlind();
	void runContinuous();
	void runInCurrentThread();

	bool noticeOnLineChanged(int lineNo, uint32_t colStart, uint32_t colEnd);
	bool noticeOnFunctionReturn();
	bool noticeOnStepsChanged(quint64 stepsDone);

	bool setTextToMargin(int lineNo, const Kumir::String &s, bool red);
	bool appendTextToMargin(int lineNo, const Kumir::String &s);
	bool clearMargin(int from, int to);

	void debuggerReset();
	void debuggerNoticeBeforePopContext();
	void debuggerNoticeAfterPopContext();
	void debuggerNoticeBeforePushContext();
	void debuggerNoticeAfterPushContext();
	void debuggerNoticeBeforeArrayInitialize(const VM::Variable &, const int[7]);
	void debuggerNoticeAfterArrayInitialize(const VM::Variable &);
	void debuggerNoticeOnValueChanged(const VM::Variable &, const int *);
	void debuggerNoticeOnBreakpointHit(
		const Kumir::String &filename,
		const quint32 lineNo
	);

	void handleAlgorhitmDone(int lineNo, quint32 colStart, quint32 colEnd);
	void handlePauseRequest();

	void removeAllBreakpoints();
	void insertOrChangeBreakpoint(bool enabled, const QString &fileName, quint32 lineNo, quint32 ignoreCount, const QString &condition);
	void insertSingleHitBreakpoint(const QString &fileName, quint32 lineNo);
	void removeBreakpoint(const QString &fileName, quint32 lineNo);

signals:
	void breakpointHit(const QString &fileName, int lineNo);
	void updateStepsCounter(quint64);
	void finishInput(const QVariantList &data);
	void lineChanged(int lineNo, quint32 colStart, quint32 colEnd);
	void output(const QString &value);
	void error(const QString &message);
	void input(const QString &format);
	void marginText(int lineNo, const QString &text);
	void marginTextReplace(int lineNo, const QString &text, bool redFgColor);
	void externalFunctionCall(
		const QString &pluginName,
		quint16 algId,
		const QVariantList &arguments
	);
	void resetModule(const QString &pluginName);
	void aboutToStop();
	void clearMarginRequest(int, int);
	void userTerminated(); // acts like QThread::finished()

protected :
	void run();

	Shared::RunInterface::RunMode _runMode;

	bool stoppingFlag_;
	QMutex *stoppingMutex_;

	bool stepDoneFlag_;
	QMutex *stepDoneMutex_;

	bool algDoneFlag_;
	QMutex *algDoneMutex_;

	bool breakHitFlag_;
	bool ignoreLineChangeFlag_;
	QMutex *breakHitMutex_;

	int originFunctionDeep_;

	QMutex *interactDoneMutex_;
	bool interactDoneFlag_;

	QVariantList inputResult_;
	QVariantList funcOptResults_;
	QVariant funcResult_;
	QString funcError_;
	mutable class std::shared_ptr<Mutex> VMMutex_;
	KumVariablesModel *_variablesModel;
	QString programLoadError_;

	Gui::SimulatedInputBuffer *stdInBuffer_;

	bool supportBreakpoints_;
	QMap<BreakpointLocation, BreakpointData> breakpoints_;
};

} // namespace KumirCodeRun

#endif // KUMIRCODERUN_RUN_H
