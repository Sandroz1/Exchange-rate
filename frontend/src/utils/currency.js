export const CURRENCIES = [
  { code: 'USD', name: 'Доллар США' },
  { code: 'EUR', name: 'Евро' },
  { code: 'CNY', name: 'Китайский юань' },
  { code: 'GBP', name: 'Фунт стерлингов' },
];

const rateFormatter = new Intl.NumberFormat('ru-RU', {
  minimumFractionDigits: 2,
  maximumFractionDigits: 4,
});

const changeFormatter = new Intl.NumberFormat('ru-RU', {
  minimumFractionDigits: 2,
  maximumFractionDigits: 2,
});

export function formatRate(value) {
  return rateFormatter.format(value);
}

export function formatChange(value) {
  if (Math.abs(value) < 0.005) {
    return '0,00%';
  }

  const sign = value > 0 ? '+' : '−';
  return sign + changeFormatter.format(Math.abs(value)) + '%';
}

function parseIsoDate(value) {
  return new Date(value + 'T00:00:00Z');
}

export function formatDate(value, options = {}) {
  if (!value) {
    return '—';
  }

  return new Intl.DateTimeFormat('ru-RU', {
    day: 'numeric',
    month: 'long',
    year: 'numeric',
    timeZone: 'UTC',
    ...options,
  }).format(parseIsoDate(value));
}

export function formatAxisDate(value) {
  return new Intl.DateTimeFormat('ru-RU', {
    day: 'numeric',
    month: 'short',
    timeZone: 'UTC',
  }).format(parseIsoDate(value));
}

export function getPeriodHistory(history, endDate, days) {
  if (!endDate) {
    return [];
  }

  const start = parseIsoDate(endDate);
  start.setUTCDate(start.getUTCDate() - (days - 1));
  const startDate = start.toISOString().slice(0, 10);

  return history.filter((point) => point.date >= startDate && point.date <= endDate);
}