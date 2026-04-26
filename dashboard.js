const DATA_URL = "/cpp_engine/output.json";

async function loadData() {
    const response = await fetch(DATA_URL, { cache: "no-store" });
    if (!response.ok) {
        throw new Error(`Could not load ${DATA_URL} (${response.status})`);
    }
    return response.json();
}

function byId(id) {
    return document.getElementById(id);
}

function formatNumber(value) {
    return Number(value ?? 0).toLocaleString();
}

function formatPercent(value) {
    return `${Number(value ?? 0).toFixed(2)}%`;
}

function winnerFrom(results) {
    const entries = Object.entries(results || {});
    if (!entries.length) {
        return "N/A";
    }
    entries.sort((a, b) => b[1] - a[1]);
    return entries[0][0];
}

function marginFrom(results) {
    const counts = Object.values(results || {}).sort((a, b) => b - a);
    return counts.length > 1 ? counts[0] - counts[1] : 0;
}

function renderError(message) {
    const target = byId("app");
    if (!target) {
        return;
    }
    target.innerHTML = `<div class="error-box">${message}</div>`;
}

function nav(current) {
    return `
        <nav class="nav">
            <a href="/" class="${current === "home" ? "active" : ""}">Overview</a>
            <a href="/results" class="${current === "results" ? "active" : ""}">Results</a>
            <a href="/timeline" class="${current === "timeline" ? "active" : ""}">Timeline</a>
        </nav>
    `;
}

function renderOverview(data) {
    const rawWinner = winnerFrom(data.rawResults);
    const cleanedWinner = winnerFrom(data.cleanedResults);
    const margin = marginFrom(data.rawResults);
    const removed = Number(data.acceptedVotes || 0) -
        Object.values(data.cleanedResults || {}).reduce((sum, value) => sum + value, 0);
    const statusClass = data.fraudDetected ? "alert" : "secure";
    const statusText = data.fraudDetected
        ? "Fraud indicators were detected in the latest engine run."
        : "No major fraud indicators were detected in the latest engine run.";

    const suspiciousRows = (data.topSuspicious || []).map((voter) => `
        <tr>
            <td>${voter.voterID}</td>
            <td>${formatNumber(voter.score)}</td>
            <td>${(voter.reasons || []).join(", ") || "No reasons exported"}</td>
        </tr>
    `).join("");

    return `
        <section class="hero">
            <div>
                <h1>E-Voting Fraud Dashboard</h1>
                <p>Static deployment powered by the latest generated simulation output from <code>cpp_engine/output.json</code>.</p>
            </div>
            ${nav("home")}
        </section>

        <section class="status-banner ${statusClass}">
            <strong>Run Status:</strong> ${statusText}
        </section>

        <section class="grid cards">
            <article class="card">
                <span class="metric-label">Registered Population</span>
                <span class="metric-value">${formatNumber(data.population)}</span>
                <span class="metric-detail">Logged attempts: ${formatNumber(data.loggedAttempts)}</span>
            </article>
            <article class="card">
                <span class="metric-label">Accepted Votes</span>
                <span class="metric-value">${formatNumber(data.acceptedVotes)}</span>
                <span class="metric-detail">Turnout: ${formatPercent(data.turnoutPercent)}</span>
            </article>
            <article class="card">
                <span class="metric-label">Suspicious Voters</span>
                <span class="metric-value ${data.suspiciousCount > 0 ? "alert" : "secure"}">${formatNumber(data.suspiciousCount)}</span>
                <span class="metric-detail">Spike windows: ${formatNumber(data.spikeWindowsTriggered)}</span>
            </article>
            <article class="card">
                <span class="metric-label">Fraud Influence Score</span>
                <span class="metric-value">${Number(data.fraudInfluenceScore ?? 0).toFixed(2)}</span>
                <span class="metric-detail">Removed vs margin: ${formatNumber(removed)} / ${formatNumber(margin)}</span>
            </article>
        </section>

        <section class="grid two">
            <article class="card">
                <h2>Election Outcome</h2>
                <ul class="list">
                    <li><strong>Raw winner:</strong> ${rawWinner}</li>
                    <li><strong>Cleaned winner:</strong> ${cleanedWinner}</li>
                    <li><strong>Margin of victory:</strong> ${formatNumber(margin)} votes</li>
                    <li><strong>Outcome stability:</strong> ${
                        rawWinner !== cleanedWinner
                            ? '<span class="text-alert">Winner changed after cleaning</span>'
                            : removed > margin
                                ? '<span class="text-alert">Suspicious votes exceed margin</span>'
                                : '<span class="text-secure">Outcome likely stable</span>'
                    }</li>
                </ul>
            </article>

            <article class="card">
                <h2>Graph Cluster Summary</h2>
                <ul class="list">
                    <li><strong>Total DSU components:</strong> ${formatNumber(data.graphClusters?.total)}</li>
                    <li><strong>Largest cluster:</strong> ${formatNumber(data.graphClusters?.largestSize)} voters</li>
                    <li><strong>Suspicious clusters:</strong> ${formatNumber(data.graphClusters?.suspiciousCount)}</li>
                </ul>
            </article>
        </section>

        <section class="grid two" style="margin-top: 18px;">
            <article class="card">
                <h2>Cleaned Candidate Counts</h2>
                <ul class="list">
                    ${Object.entries(data.cleanedResults || {}).map(([candidate, count]) =>
                        `<li><strong>${candidate}</strong>: ${formatNumber(count)}</li>`).join("")}
                </ul>
            </article>

            <article class="card">
                <h2>Rejection Breakdown</h2>
                <ul class="list">
                    <li><strong>Unregistered:</strong> ${formatNumber(data.rejectionCounts?.unregistered)}</li>
                    <li><strong>Duplicate:</strong> ${formatNumber(data.rejectionCounts?.duplicate)}</li>
                    <li><strong>Underage:</strong> ${formatNumber(data.rejectionCounts?.underage)}</li>
                </ul>
            </article>
        </section>

        <section class="card" style="margin-top: 18px;">
            <h2>Top Suspicious Voters</h2>
            ${suspiciousRows ? `
                <table class="table">
                    <thead>
                        <tr>
                            <th>Voter ID</th>
                            <th>Score</th>
                            <th>Reasons</th>
                        </tr>
                    </thead>
                    <tbody>${suspiciousRows}</tbody>
                </table>
            ` : '<p class="muted">No suspicious voters exported.</p>'}
        </section>
    `;
}

function renderResults(data) {
    return `
        <section class="hero">
            <div>
                <h1>Election Results</h1>
                <p>Raw and cleaned vote counts from the latest generated engine output.</p>
            </div>
            ${nav("results")}
        </section>

        <section class="grid two">
            <article class="card chart-wrap">
                <h2>Raw Results</h2>
                <canvas id="rawChart"></canvas>
            </article>
            <article class="card chart-wrap">
                <h2>Cleaned Results</h2>
                <canvas id="cleanedChart"></canvas>
            </article>
        </section>
    `;
}

function drawResultsCharts(data) {
    const rawEntries = Object.entries(data.rawResults || {});
    const cleanedEntries = Object.entries(data.cleanedResults || {});

    new Chart(byId("rawChart"), {
        type: "bar",
        data: {
            labels: rawEntries.map(([candidate]) => candidate),
            datasets: [{
                label: "Votes",
                data: rawEntries.map(([, count]) => count),
                backgroundColor: "rgba(140, 63, 43, 0.58)",
                borderColor: "rgba(140, 63, 43, 1)",
                borderWidth: 1
            }]
        },
        options: { responsive: true, scales: { y: { beginAtZero: true } } }
    });

    new Chart(byId("cleanedChart"), {
        type: "bar",
        data: {
            labels: cleanedEntries.map(([candidate]) => candidate),
            datasets: [{
                label: "Votes",
                data: cleanedEntries.map(([, count]) => count),
                backgroundColor: "rgba(15, 118, 110, 0.52)",
                borderColor: "rgba(15, 118, 110, 1)",
                borderWidth: 1
            }]
        },
        options: { responsive: true, scales: { y: { beginAtZero: true } } }
    });
}

function renderTimeline(data) {
    return `
        <section class="hero">
            <div>
                <h1>Vote Timeline</h1>
                <p>Per-minute vote activity with the current spike threshold overlay.</p>
            </div>
            ${nav("timeline")}
        </section>

        <section class="card chart-wrap">
            <canvas id="timelineChart"></canvas>
        </section>
    `;
}

function drawTimelineChart(data) {
    const timeline = data.timeline || {};
    const minutes = Object.keys(timeline).map(Number).sort((a, b) => a - b);
    const values = minutes.map((minute) => timeline[String(minute)] ?? timeline[minute]);
    const threshold = 100;

    new Chart(byId("timelineChart"), {
        type: "line",
        data: {
            labels: minutes.map((minute) => `Minute ${minute}`),
            datasets: [
                {
                    label: "Votes Per Minute",
                    data: values,
                    borderColor: "rgba(140, 63, 43, 1)",
                    backgroundColor: "rgba(140, 63, 43, 0.18)",
                    fill: true,
                    tension: 0.18,
                    pointBackgroundColor: values.map((value) => value > threshold ? "#b42318" : "#8c3f2b"),
                    pointRadius: values.map((value) => value > threshold ? 5 : 2)
                },
                {
                    label: "Spike Threshold",
                    data: new Array(values.length).fill(threshold),
                    borderColor: "rgba(15, 118, 110, 0.9)",
                    borderDash: [6, 6],
                    fill: false,
                    pointRadius: 0
                }
            ]
        },
        options: {
            responsive: true,
            scales: {
                y: { beginAtZero: true, title: { display: true, text: "Vote Count" } },
                x: { title: { display: true, text: "Time Window" } }
            }
        }
    });
}

async function boot(page) {
    try {
        const data = await loadData();
        const app = byId("app");
        if (!app) {
            return;
        }

        if (page === "results") {
            app.innerHTML = renderResults(data);
            drawResultsCharts(data);
            return;
        }

        if (page === "timeline") {
            app.innerHTML = renderTimeline(data);
            drawTimelineChart(data);
            return;
        }

        app.innerHTML = renderOverview(data);
    } catch (error) {
        renderError(`Dashboard load failed: ${error.message}`);
    }
}

window.DashboardApp = { boot };
