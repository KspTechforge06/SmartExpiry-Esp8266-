/**
 * FreshTrack — Frontend SPA Application
 * Vanilla JavaScript, Fetch API, no frameworks
 */

// ==== Global State ====
const appState = {
    foods: [],
    notifications: [],
    currentPage: 'dashboard',
    apiKey: localStorage.getItem('freshtrack_apikey') || '',
    muteToken: null,
};

// ==== Configuration ====
const API_BASE = location.protocol + '//' + location.hostname + (location.port ? ':' + location.port : '');
const POLL_INTERVAL = 15000; // 15 seconds
let pollInterval = null;

// ==== Toast Notifications ====
function showToast(message, type = 'info', duration = 3000) {
    const container = document.getElementById('toast-container');
    const toast = document.createElement('div');
    toast.className = `toast ${type}`;
    toast.textContent = message;
    container.appendChild(toast);

    setTimeout(() => {
        toast.remove();
    }, duration);
}

// ==== API Helpers ====
async function apiCall(endpoint, method = 'GET', data = null) {
    try {
        const options = {
            method,
            headers: {
                'Content-Type': 'application/json',
            },
        };

        if (appState.apiKey) {
            options.headers['X-FreshTrack-Key'] = appState.apiKey;
        }

        if (data) {
            options.body = JSON.stringify(data);
        }

        const response = await fetch(API_BASE + endpoint, options);
        if (!response.ok) {
            throw new Error(`HTTP ${response.status}`);
        }

        return await response.json();
    } catch (error) {
        console.error(`API error on ${endpoint}:`, error);
        showToast(`Error: ${error.message}`, 'error');
        return null;
    }
}

// ==== Page Navigation ====
function navigateTo(page) {
    // Hide all pages
    document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
    // Show selected page
    const pageEl = document.getElementById(`page-${page}`);
    if (pageEl) {
        pageEl.classList.add('active');
        appState.currentPage = page;
    }

    // Update nav active state
    document.querySelectorAll('.nav-menu a').forEach(link => {
        link.classList.remove('active');
    });
    document.querySelector(`[data-page="${page}"]`).classList.add('active');

    // Load page-specific data
    switch (page) {
        case 'dashboard':
            updateDashboard();
            break;
        case 'inventory':
            loadFoods().then(() => renderInventory());
            break;
        case 'calendar':
            renderCalendar();
            break;
        case 'notifications':
            renderNotifications();
            break;
        case 'device':
            updateDeviceInfo();
            break;
    }
}

// ==== Dashboard ====
async function updateDashboard() {
    await loadFoods();  // Reload foods to get latest
    
    const dashboard = await apiCall('/api/dashboard');
    if (!dashboard) return;

    document.getElementById('stat-total').textContent = dashboard.totalItems || 0;
    document.getElementById('stat-fresh').textContent = dashboard.freshByDate || 0;
    document.getElementById('stat-soon').textContent = dashboard.expiringSoon || 0;
    document.getElementById('stat-urgent').textContent = dashboard.urgentItems || 0;
    document.getElementById('stat-expired').textContent = dashboard.expiredItems || 0;

    // Environment
    const sensors = await apiCall('/api/sensors');
    if (sensors && sensors.valid) {
        document.getElementById('env-temp').textContent = sensors.temperature?.toFixed(1) + ' °C' || '--';
        document.getElementById('env-humidity').textContent = sensors.humidity?.toFixed(0) + '%' || '--';
        document.getElementById('env-status').textContent = 'OK';
        document.getElementById('env-status').className = 'status';
    } else {
        document.getElementById('env-status').textContent = 'FAIL';
        document.getElementById('env-status').className = 'status' + (sensors?.connected ? '' : ' disconnected');
    }

    // Device status
    const timeResp = await apiCall('/api/time');
    document.getElementById('time-status').textContent = timeResp?.valid ? 'Yes' : 'No';
    document.getElementById('time-status').className = 'badge ' + (timeResp?.valid ? 'synced' : 'unsynced');

    // Wi-Fi status (simple check via device endpoint)
    const device = await apiCall('/api/device');
    if (device) {
        document.getElementById('wifi-status').textContent = (device.wifiStatus || 'Unknown').toUpperCase();
        document.getElementById('wifi-status').className = 'badge ' + (device.wifiStatus === 'connected' ? 'online' : 'offline');
        document.getElementById('device-uptime').textContent = formatUptime(device.uptime);
    }

    // Upcoming expiries
    await loadFoods();
    renderUpcomingExpiries();
}

function renderUpcomingExpiries() {
    const list = document.getElementById('upcoming-expiries');
    const upcoming = appState.foods
        .filter(f => f.status === 0) // Active items
        .sort((a, b) => a.expiryDate.localeCompare(b.expiryDate))
        .slice(0, 5);

    if (upcoming.length === 0) {
        list.innerHTML = '<li class="placeholder">No items expiring soon</li>';
        return;
    }

    list.innerHTML = upcoming.map(f => {
        const days = getDaysRemaining(f.expiryDate);
        const statusClass = days > 3 ? 'fresh' : days > 1 ? 'warning' : days === 1 ? 'urgent' : 'expired';
        return `<li class="stat-${statusClass}">${f.name} — expires ${f.expiryDate} (${days}d)</li>`;
    }).join('');
}

// ==== Inventory ====
async function loadFoods() {
    const response = await apiCall('/api/foods');
    if (!response) return;
    appState.foods = response.items || [];
}

function renderInventory() {
    const container = document.getElementById('inventory-list');
    const search = document.getElementById('search-foods').value.toLowerCase();
    const category = document.getElementById('filter-category').value;

    let filtered = appState.foods.filter(f => {
        const nameMatch = f.name.toLowerCase().includes(search);
        const catMatch = !category || f.category === category;
        const activeMatch = f.status === 0; // Only show active
        return nameMatch && catMatch && activeMatch;
    });

    if (filtered.length === 0) {
        container.innerHTML = '<div class="placeholder">No items matching filter</div>';
        return;
    }

    container.innerHTML = filtered.map(f => createFoodCard(f)).join('');

    // Add event listeners
    document.querySelectorAll('.item-actions button').forEach(btn => {
        btn.addEventListener('click', handleFoodAction);
    });
}

function createFoodCard(food) {
    const days = getDaysRemaining(food.expiryDate);
    let status, statusClass;
    if (days > 3) {
        status = 'Fresh';
        statusClass = 'fresh';
    } else if (days >= 2 && days <= 3) {
        status = 'Expiring Soon';
        statusClass = 'expiring';
    } else if (days === 1) {
        status = 'Urgent';
        statusClass = 'urgent';
    } else {
        status = 'Expired';
        statusClass = 'expired';
    }

    return `
        <div class="inventory-item">
            <div class="item-header">
                <div>
                    <div class="item-name">${escapeHtml(food.name)}</div>
                    <div class="item-category">${food.category}</div>
                </div>
                <div class="item-status ${statusClass}">${status}</div>
            </div>
            <div class="item-body">
                <div class="item-detail">
                    <span class="label">Quantity:</span>
                    <span class="value">${food.quantity} ${food.unit}</span>
                </div>
                <div class="item-detail">
                    <span class="label">Expiry:</span>
                    <span class="value">${food.expiryDate}</span>
                </div>
                <div class="item-detail">
                    <span class="label">Days Left:</span>
                    <span class="value">${days}</span>
                </div>
                <div class="item-detail">
                    <span class="label">Location:</span>
                    <span class="value">${food.storageLocation || '-'}</span>
                </div>
                ${food.notes ? `<div class="item-detail"><span class="label">Notes:</span><span class="value">${escapeHtml(food.notes)}</span></div>` : ''}
                <div class="item-actions">
                    <button data-action="edit" data-id="${food.id}">Edit</button>
                    <button data-action="consumed" data-id="${food.id}">Consumed</button>
                    <button data-action="delete" data-id="${food.id}">Delete</button>
                </div>
            </div>
        </div>
    `;
}

async function handleFoodAction(e) {
    const action = e.target.dataset.action;
    const id = e.target.dataset.id;

    if (action === 'edit') {
        const food = appState.foods.find(f => f.id === id);
        if (food) {
            populateFormWithFood(food);
            navigateTo('add-food');
        }
    } else if (action === 'consumed' || action === 'discarded') {
        // Not fully implemented; would need API endpoints
        showToast(`Marked as ${action}`, 'info');
    } else if (action === 'delete') {
        if (confirm('Delete this item?')) {
            const result = await apiCall(`/api/foods/${id}`, 'DELETE');
            if (result) {
                showToast('Item deleted', 'success');
                await loadFoods();
                renderInventory();
            }
        }
    }
}

// ==== Add Food Form ====
function setupAddFoodForm() {
    const form = document.getElementById('form-add-food');
    form.addEventListener('submit', async (e) => {
        e.preventDefault();
        
        // Collect form data
        const formData = new FormData(form);
        const data = {
            name: formData.get('name'),
            category: formData.get('category'),
            quantity: parseInt(formData.get('quantity')),
            unit: formData.get('unit'),
            purchaseDate: formData.get('purchaseDate') || '',
            expiryDate: formData.get('expiryDate'),
            storageLocation: formData.get('storageLocation') || '',
            notes: formData.get('notes') || ''
        };

        // Validate required fields
        if (!data.name || !data.expiryDate) {
            showToast('Please fill in all required fields', 'error');
            return;
        }

        const result = await apiCall('/api/foods', 'POST', data);
        if (result) {
            showToast('Food item added!', 'success');
            form.reset();
            await loadFoods();
            navigateTo('inventory');
        }
    });

    document.getElementById('btn-cancel-form').addEventListener('click', () => {
        form.reset();
        navigateTo('inventory');
    });

    document.getElementById('btn-add-quick').addEventListener('click', () => {
        navigateTo('add-food');
    });
}

function populateFormWithFood(food) {
    const form = document.getElementById('form-add-food');
    form.elements['name'].value = food.name;
    form.elements['category'].value = food.category;
    form.elements['quantity'].value = food.quantity;
    form.elements['unit'].value = food.unit;
    form.elements['purchaseDate'].value = food.purchaseDate;
    form.elements['expiryDate'].value = food.expiryDate;
    form.elements['storageLocation'].value = food.storageLocation;
    form.elements['notes'].value = food.notes;
}

// ==== Calendar ====
function renderCalendar() {
    const container = document.getElementById('calendar');
    if (!container) return;

    const today = new Date();
    const year = today.getFullYear();
    const month = today.getMonth();

    const firstDay = new Date(year, month, 1);
    const lastDay = new Date(year, month + 1, 0);
    const prevLastDay = new Date(year, month, 0).getDate();
    const nextDays = 7 - lastDay.getDay() - 1;

    let html = `
        <div class="calendar-header">
            <button>&lt;</button>
            <div>${firstDay.toLocaleDateString('en-US', { month: 'long', year: 'numeric' })}</div>
            <button>&gt;</button>
        </div>
        <div class="calendar">
    `;

    // Days of week headers
    const daysOfWeek = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
    daysOfWeek.forEach(day => {
        html += `<div class="calendar-day header">${day}</div>`;
    });

    // Previous month's days
    for (let i = prevLastDay - firstDay.getDay() + 1; i <= prevLastDay; i++) {
        html += `<div class="calendar-day other-month">${i}</div>`;
    }

    // Current month's days
    for (let i = 1; i <= lastDay.getDate(); i++) {
        const dateStr = `${year}-${String(month + 1).padStart(2, '0')}-${String(i).padStart(2, '0')}`;
        const expiringOnDate = appState.foods.filter(f =>
            f.expiryDate === dateStr && f.status === 0
        );

        let classes = 'calendar-day';
        if (expiringOnDate.length > 0) {
            const daysLeft = getDaysRemaining(dateStr);
            if (daysLeft < 0) {
                classes += ' has-expired';
            } else if (daysLeft <= 1) {
                classes += ' has-urgent';
            } else {
                classes += ' has-expiry';
            }
        }

        html += `<div class="${classes}" title="${expiringOnDate.length} items">${i}</div>`;
    }

    // Next month's days
    for (let i = 1; i <= nextDays; i++) {
        html += `<div class="calendar-day other-month">${i}</div>`;
    }

    html += '</div>';
    container.innerHTML = html;
}

// ==== Notifications ====
async function renderNotifications() {
    const response = await apiCall('/api/notifications');
    if (!response) return;

    const list = document.getElementById('notifications-list');
    const notifs = response.notifications || [];

    if (notifs.length === 0) {
        list.innerHTML = '<div class="placeholder">No notifications</div>';
        return;
    }

    list.innerHTML = notifs.map(n => `
        <div class="notification-item ${n.read ? 'read' : ''}">
            <div class="notification-content">
                <h4>${n.title}</h4>
                <p>${escapeHtml(n.body)}</p>
            </div>
            <div class="notification-actions">
                <button data-notif-id="${n.id}" class="btn-dismiss">Dismiss</button>
            </div>
        </div>
    `).join('');
}

// ==== Device Settings ====
async function updateDeviceInfo() {
    const device = await apiCall('/api/device');
    if (!device) return;

    document.getElementById('device-name').textContent = device.name || 'FreshTrack';
    document.getElementById('device-version').textContent = device.version || '-';
    document.getElementById('device-ip').textContent = device.localIP || device.apIP || '-';
    document.getElementById('device-uptime-full').textContent = formatUptime(device.uptime);
    document.getElementById('device-heap').textContent = `${(device.heapFree / 1024).toFixed(1)} KB free`;

    // Load settings
    const settings = await apiCall('/api/settings');
    if (settings) {
        document.getElementById('setting-buzzer-enabled').checked = settings.buzzerEnabled !== false;
        document.getElementById('setting-temp-warn').value = settings.tempWarn || 30;
        document.getElementById('setting-humid-warn').value = settings.humWarn || 75;
    }
}

function setupDeviceControls() {
    document.getElementById('btn-buzzer-test').addEventListener('click', async () => {
        await apiCall('/api/buzzer/test', 'POST');
        showToast('Buzzer test sent', 'info');
    });

    document.getElementById('btn-buzzer-mute').addEventListener('click', async () => {
        await apiCall('/api/buzzer/mute', 'POST', { mute: true });
        showToast('Buzzer muted', 'info');
    });

    document.getElementById('btn-sync-time').addEventListener('click', async () => {
        const timestamp = Math.floor(Date.now() / 1000);
        const offset = new Date().getTimezoneOffset() * -1;
        const result = await apiCall('/api/time/sync', 'POST', {
            timestamp,
            timezoneOffsetMinutes: offset,
        });
        if (result) {
            showToast('Time synced!', 'success');
        }
    });

    document.getElementById('btn-export').addEventListener('click', async () => {
        const data = await apiCall('/api/export');
        if (data) {
            const blob = new Blob([JSON.stringify(data, null, 2)], { type: 'application/json' });
            const url = URL.createObjectURL(blob);
            const a = document.createElement('a');
            a.href = url;
            a.download = 'freshtrack-inventory.json';
            a.click();
            showToast('Inventory exported', 'success');
        }
    });

    document.getElementById('btn-restart').addEventListener('click', async () => {
        if (confirm('Restart the device? The dashboard will disconnect temporarily.')) {
            await apiCall('/api/restart', 'POST');
            showToast('Device restarting...', 'info');
        }
    });

    document.getElementById('btn-clear-notifs').addEventListener('click', async () => {
        await apiCall('/api/notifications/clear', 'POST');
        showToast('Notifications cleared', 'success');
        renderNotifications();
    });
}

// ==== Utilities ====
function getDaysRemaining(expiryDate) {
    const today = new Date();
    today.setHours(0, 0, 0, 0);
    const expiry = new Date(expiryDate + 'T00:00:00');
    const diff = expiry - today;
    return Math.floor(diff / (1000 * 60 * 60 * 24));
}

function formatUptime(seconds) {
    if (!seconds) return '-';
    const days = Math.floor(seconds / 86400);
    const hours = Math.floor((seconds % 86400) / 3600);
    return `${days}d ${hours}h`;
}

function escapeHtml(text) {
    if (!text) return '';
    const map = {
        '&': '&amp;',
        '<': '&lt;',
        '>': '&gt;',
        '"': '&quot;',
        "'": '&#39;',
    };
    return text.replace(/[&<>"']/g, m => map[m]);
}

// ==== Polling ====
function startPolling() {
    if (pollInterval) clearInterval(pollInterval);
    pollInterval = setInterval(async () => {
        // Poll based on current page
        if (appState.currentPage === 'dashboard') {
            updateDashboard();
        } else if (appState.currentPage === 'notifications') {
            renderNotifications();
        }
    }, POLL_INTERVAL);
}

// ==== Initialization ====
document.addEventListener('DOMContentLoaded', () => {
    // Setup navigation
    document.querySelectorAll('.nav-menu a').forEach(link => {
        link.addEventListener('click', (e) => {
            e.preventDefault();
            const page = e.target.dataset.page;
            navigateTo(page);
        });
    });

    // Setup search and filters
    document.getElementById('search-foods').addEventListener('input', renderInventory);
    document.getElementById('filter-category').addEventListener('change', renderInventory);

    // Setup forms and controls
    setupAddFoodForm();
    setupDeviceControls();

    // Load initial data
    loadFoods();
    navigateTo('dashboard');
    startPolling();
});
