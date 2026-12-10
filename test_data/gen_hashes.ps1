# Вспомогательный скрипт: генерирует SHA-256 хэши тестовых паролей преподавателей.
# Используется только для подготовки test_data/seed_non_plan.sql; в репозиторий не нужен.
$names = @(
  'Ivanov','Smirnova','Kuznetsov','Popova','Vasiliev','Sokolova','Mihailov','Novikova',
  'Fedorov','Morozova','Volkov','Petrova','Lebedev','Orlova','Kozlov','Egorova',
  'Pavlov','Sidorova','Semenov','Golubeva','Vinogradov','Bogdanova','Vorobyov','Zaytseva',
  'Pavlova','Nikolaev','Kuzmina','Solovyov','Vasilyeva','Romanov'
)
foreach ($n in $names) {
  $p = $n + '2026!'
  $h = [BitConverter]::ToString(
    [System.Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($p))
  ).Replace('-','').ToLower()
  Write-Output "$p $h"
}
