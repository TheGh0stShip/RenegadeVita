#pragma once

// The original error title and Yes/No labels are in the translation
// database. There is no rank-specific retry question in the retail set.
namespace RenegadeRankWarning {
// Both the original dialog and the trace run on the frontend thread.
inline unsigned &Prompt_Generation()
{
	static unsigned generation = 0;
	return generation;
}

inline const wchar_t *Text(unsigned language)
{
	switch (language) {
	case TranslateDBClass::LANGID_FRENCH: return L"Rang non enregistré. Réessayer ?";
	case TranslateDBClass::LANGID_GERMAN: return L"Rang nicht gespeichert. Erneut versuchen?";
	case TranslateDBClass::LANGID_SPANISH: return L"No se guardó el rango. ¿Reintentar?";
	case TranslateDBClass::LANGID_CHINESE: return L"未能保存任务评级。是否重试？";
	case TranslateDBClass::LANGID_JAPANESE: return L"ランクを保存できませんでした。再試行しますか？";
	case TranslateDBClass::LANGID_KOREAN: return L"등급을 저장하지 못했습니다. 다시 시도할까요?";
	default: return L"Mission rank not saved. Try again?";
	}
}
} // namespace RenegadeRankWarning
