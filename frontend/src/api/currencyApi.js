async function requestJson(url, signal) {
  let response;
  try {
    response = await fetch(url, {
      headers: { Accept: 'application/json' },
      signal,
    });
  } catch (error) {
    if (error.name === 'AbortError') {
      throw error;
    }
    throw new Error('Не удалось связаться с сервером. Проверьте, запущен ли backend.');
  }

  let data;
  try {
    data = await response.json();
  } catch {
    throw new Error('Сервер вернул некорректный ответ. Попробуйте ещё раз.');
  }

  if (!response.ok) {
    throw new Error(data?.error || 'Не удалось получить данные. Попробуйте ещё раз.');
  }

  return data;
}

export async function fetchRates(signal) {
  const data = await requestJson('/api/rates', signal);
  const expectedCodes = ['USD', 'EUR', 'CNY', 'GBP'];

  if (
    typeof data.date !== 'string' ||
    !Array.isArray(data.currencies) ||
    data.currencies.length !== expectedCodes.length
  ) {
    throw new Error('Сервер вернул неполный список курсов.');
  }

  const validCurrencies = data.currencies.every((currency) =>
    expectedCodes.includes(currency.code) &&
    Number.isFinite(Number(currency.rate)) &&
    Number(currency.rate) > 0 &&
    Number.isFinite(Number(currency.change))
  );

  if (!validCurrencies) {
    throw new Error('Сервер вернул некорректные значения курсов.');
  }

  return data;
}

export async function fetchHistory(currency, endDate, signal) {
  const params = new URLSearchParams({ currency, endDate });
  const data = await requestJson('/api/history?' + params.toString(), signal);

  if (data.currency !== currency || !Array.isArray(data.history)) {
    throw new Error('Сервер вернул некорректную историю курса.');
  }

  return data.history;
}