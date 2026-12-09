#pragma once
namespace forest {
enum class ShutdownResult { Ready, SaveFailed, WakeFailed };
template<class Save,class Release,class Arm>
ShutdownResult prepareShutdown(Save save,Release release,Arm arm) {
 if(!save())return ShutdownResult::SaveFailed;
 release();
 if(!arm())return ShutdownResult::WakeFailed;
 return ShutdownResult::Ready;
}
}
