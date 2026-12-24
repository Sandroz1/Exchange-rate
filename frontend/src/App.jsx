import { useEffect, useMemo, useState } from 'react';
import { AlertCircle, RefreshCw } from 'lucide-react';
import { fetchHistory, fetchRates } from './api/currencyApi.js';
import CurrencyCard from './components/CurrencyCard.jsx';
import Header from './components/Header.jsx';
import HistoryChart from './components/HistoryChart.jsx';
import RatesTable from './components/RatesTable.jsx';
import { CURRENCIES, formatDate, getPeriodHistory } from './utils/currency.js';

export default function App() {
  const [rates, setRates] = useState(null);
  const [ratesLoading, setRatesLoading] = useState(true);
  const [ratesError, setRatesError] = useState('');
  const [selectedCurrency, setSelectedCurrency] = useState('USD');
  const [period, setPeriod] = useState(30);
  const [history, setHistory] = useState([]);
  const [historyLoading, setHistoryLoading] = useState(false);
  const [historyError, setHistoryError] = useState('');
  const [refreshKey, setRefreshKey] = useState(0);
  const [ratesVersion, setRatesVersion] = useState(0);
  const [historyRetryKey, setHistoryRetryKey] = useState(0);

  useEffect(() => {
    const controller = new AbortController();

    async function loadRates() {
      setRatesLoading(true);
      setRatesError('');

      try {
        const data = await fetchRates(controller.signal);
        setRates(data);
        setRatesVersion((value) => value + 1);
      } catch (error) {
        if (!controller.signal.aborted) {
          setRatesError(error.message || 'Не удалось загрузить курсы.');
        }
      } finally {
        if (!controller.signal.aborted) {
          setRatesLoading(false);
        }
      }
    }

    loadRates();
    return () => controller.abort();
  }, [refreshKey]);

  useEffect(() => {
    if (!rates?.date) {
      return undefined;
    }

    const controller = new AbortController();

    async function loadHistory() {
      setHistoryLoading(true);
      setHistoryError('');
      setHistory([]);

      try {
        const data = await fetchHistory(
          selectedCurrency,
          rates.date,
          controller.signal,
        );
        setHistory(data);
      } catch (error) {
        if (!controller.signal.aborted) {
          setHistoryError(error.message || 'Не удалось загрузить историю курса.');
        }
      } finally {
        if (!controller.signal.aborted) {
          setHistoryLoading(false);
        }
      }
    }

    loadHistory();
    return () => controller.abort();
  }, [rates?.date, selectedCurrency, ratesVersion, historyRetryKey]);

  const selectedCurrencyInfo = CURRENCIES.find(
    (currency) => currency.code === selectedCurrency,
  );

  const chartData = useMemo(
    () => getPeriodHistory(history, rates?.date, period),
    [history, rates?.date, period],
  );

  function retryHistory() {
    setHistoryRetryKey((value) => value + 1);
  }

  function refreshAll() {
    setRefreshKey((value) => value + 1);
  }

  if (!rates && ratesLoading) {
    return (
      <div className="app-shell">
        <Header date="" loading onRefresh={refreshAll} />
        <main className="dashboard dashboard--loading">
          <div className="loading-state">
            <span className="loading-state__icon"><RefreshCw size={21} /></span>
            <strong>Загружаем курсы валют</strong>
            <span>Получаем последние данные Банка России…</span>
          </div>
        </main>
      </div>
    );
  }

  if (!rates && ratesError) {
    return (
      <div className="app-shell">
        <Header date="" loading={false} onRefresh={refreshAll} />
        <main className="dashboard dashboard--error">
          <div className="error-state">
            <span className="error-state__icon"><AlertCircle size={24} /></span>
            <h1>Не удалось загрузить курсы</h1>
            <p>{ratesError}</p>
            <button className="primary-button" type="button" onClick={refreshAll}>
              <RefreshCw size={16} /> Попробовать снова
            </button>
            <span className="error-state__hint">Проверьте, запущен ли backend на порту 8080.</span>
          </div>
        </main>
      </div>
    );
  }

  return (
    <div className="app-shell" id="top">
      <Header
        date={rates ? formatDate(rates.date) : ''}
        loading={ratesLoading}
        onRefresh={refreshAll}
      />

      <main className="dashboard">
        <section className="page-heading">
          <div>
            <span className="eyebrow">ОФИЦИАЛЬНЫЕ ДАННЫЕ</span>
            <h1>Курсы валют</h1>
            <p>Следите за изменением иностранных валют к российскому рублю.</p>
          </div>
          <div className="page-heading__date">
            <span>Дата действия курса</span>
            <strong>{rates ? formatDate(rates.date) : 'Загрузка…'}</strong>
          </div>
        </section>

        {ratesError && (
          <div className="inline-error" role="status">
            <AlertCircle size={16} />
            <span>Не удалось обновить данные: {ratesError}. Показаны последние загруженные значения.</span>
            <button type="button" onClick={refreshAll}>Повторить</button>
          </div>
        )}

        <section className="currencies-section" aria-labelledby="currencies-title">
          <div className="section-heading">
            <div>
              <h2 id="currencies-title">Текущие курсы</h2>
              <p>Изменение к предыдущему действовавшему курсу</p>
            </div>
            <span className="section-count">4 валюты</span>
          </div>

          <div className="currency-grid">
            {rates.currencies.map((currency) => {
              const currencyInfo = CURRENCIES.find((item) => item.code === currency.code);
              if (!currencyInfo) {
                return null;
              }

              return (
                <CurrencyCard
                  key={currency.code}
                  currency={{ ...currency, name: currencyInfo.name }}
                  selected={selectedCurrency === currency.code}
                  onSelect={() => setSelectedCurrency(currency.code)}
                />
              );
            })}
          </div>
        </section>

        <section className="dashboard-grid" aria-label="История и таблица курсов">
          <HistoryChart
            currency={selectedCurrency}
            currencyName={selectedCurrencyInfo?.name || ''}
            period={period}
            onPeriodChange={setPeriod}
            data={chartData}
            loading={historyLoading}
            error={historyError}
            onRetry={retryHistory}
          />
          <RatesTable
            currencies={rates.currencies.map((currency) => ({
              ...currency,
              name: CURRENCIES.find((item) => item.code === currency.code)?.name || currency.code,
            }))}
            selectedCurrency={selectedCurrency}
            onSelect={setSelectedCurrency}
          />
        </section>

        <footer className="page-footer">
          <span>Курсы предоставлены Банком России</span>
          <a href="https://www.cbr.ru/" target="_blank" rel="noreferrer">cbr.ru</a>
        </footer>
      </main>
    </div>
  );
}