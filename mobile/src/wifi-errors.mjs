export function wifiErrorMessage(error) {
 const messages={
  userDenied:'Подключение отменено. Нажмите «Подключиться повторно» и подтвердите запрос телефона.',
  couldNotEnableWifi:'Включите Wi-Fi на телефоне и повторите подключение.',
  locationPermissionMissing:'Разрешите геолокацию для AziBox в настройках приложения.',
  locationPermissionDenied:'Разрешите геолокацию для AziBox в настройках приложения.',
  locationServicesOff:'Включите геолокацию телефона: Android использует её для поиска Wi-Fi.',
  locationServicesDisabled:'Включите геолокацию телефона и повторите подключение.',
  couldNotDetectSSID:'Бокс не найден. Проверьте питание и подойдите ближе.',
  didNotFindNetwork:'Сеть бокса не найдена. Проверьте питание и подойдите ближе.',
  authenticationErrorOccurred:'Не подошли данные сети. Обновите прошивку бокса и подключитесь заново.',
  timeoutOccurred:'Телефон не успел подключиться. Подойдите ближе к боксу и повторите.',
  android10ImmediatelyDroppedConnection:'Телефон разорвал связь с боксом. Повторите подключение и подтвердите работу без интернета.',
  unableToConnect:'Не удалось подключиться к боксу. Проверьте питание, Wi-Fi и повторите.'
 };
 return messages[error?.code] || 'Не удалось подключиться к Wi-Fi бокса. Проверьте питание, разрешения и повторите.';
}
