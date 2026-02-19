        // ============== التهيئة والمتغيرات ==============
        const routePrefix = window.location.pathname.startsWith('/bot') ? '/bot' : '';
        const rulesBody = document.getElementById('rulesBody');
        const addForm = document.getElementById('addForm');
        const submitBtn = document.getElementById('submitBtn');
        const refreshBtn = document.getElementById('refreshBtn');
        const editModal = new bootstrap.Modal(document.getElementById('editModal'));
        const searchInput = document.getElementById('searchInput');

        let rulesMap = new Map();
        let allRules = [];
        let ws = null;
        let wsReconnectTimer = null;
        let notificationTimeout = null;

        // ============== دوال مساعدة ==============
        function escapeHtml(value) {
            return String(value ?? '')
                .replace(/&/g, '&amp;')
                .replace(/</g, '&lt;')
                .replace(/>/g, '&gt;')
                .replace(/"/g, '&quot;')
                .replace(/'/g, '&#39;');
        }

        function normalizeBool(value) {
            return value === true || value === 'true' || value === '1' || value === 1;
        }

        function showNotification(message, type = 'success') {
            const old = document.querySelector('.notification');
            if (old) old.remove();

            const notif = document.createElement('div');
            notif.className = `notification notification-${type}`;
            notif.innerHTML = `
                <i class="fas fa-${type === 'success' ? 'check-circle' : 'exclamation-circle'}"></i>
                <span>${escapeHtml(message)}</span>
            `;
            document.body.appendChild(notif);

            if (notificationTimeout) clearTimeout(notificationTimeout);
            notificationTimeout = setTimeout(() => notif.remove(), 3000);
        }

        function updateStats(rules) {
            const total = rules.length;
            const active = rules.filter(r => normalizeBool(r.is_active)).length;
            document.getElementById('totalRules').textContent = total;
            document.getElementById('activeRules').textContent = active;
            document.getElementById('lastUpdate').textContent = new Date().toLocaleTimeString('ar-EG', { hour12: false });
        }

        // ============== عرض القواعد (متجاوب مع الجوال) ==============
        function renderRules(rules) {
            rulesMap.clear();
            allRules = rules;

            if (!rules || rules.length === 0) {
                rulesBody.innerHTML = `
                    <tr>
                        <td colspan="5" class="text-center py-5">
                            <i class="fas fa-inbox fa-3x text-muted mb-3"></i>
                            <p class="text-muted">لا توجد قواعد مضافة بعد</p>
                        </td>
                    </tr>
                `;
                updateStats([]);
                return;
            }

            let html = '';
            for (const rule of rules) {
                rulesMap.set(String(rule.id), rule);
                const active = normalizeBool(rule.is_active);

                // إضافة data-label للعرض على الجوال
                html += `
                    <tr data-id="${escapeHtml(rule.id)}">
                        <td data-label="ID"><span class="fw-bold">#${escapeHtml(rule.id)}</span></td>
                        <td data-label="الكلمة"><span class="fw-bold text-primary-solid">${escapeHtml(rule.keyword)}</span></td>
                        <td data-label="الرد">${escapeHtml(rule.reply_text)}</td>
                        <td data-label="الحالة">
                            <span class="badge-modern ${active ? 'badge-active' : 'badge-inactive'}">
                                <i class="fas fa-${active ? 'check-circle' : 'times-circle'}"></i>
                                ${active ? 'نشط' : 'متوقف'}
                            </span>
                        </td>
                        <td data-label="الإجراءات">
                            <div class="action-buttons">
                                <button type="button" class="action-btn btn-edit editBtn" data-id="${escapeHtml(rule.id)}">
                                    <i class="fas fa-edit"></i>
                                </button>
                                <button type="button" class="action-btn btn-delete deleteBtn" data-id="${escapeHtml(rule.id)}">
                                    <i class="fas fa-trash"></i>
                                </button>
                            </div>
                        </td>
                    </tr>
                `;
            }
            rulesBody.innerHTML = html;
            updateStats(rules);
        }

        // ============== جلب القواعد ==============
        async function loadRules() {
            try {
                const res = await fetch(routePrefix + '/api/rules');
                if (!res.ok) throw new Error();
                const data = await res.json();
                renderRules(Array.isArray(data) ? data : []);
            } catch {
                rulesBody.innerHTML = `
                    <tr>
                        <td colspan="5" class="text-center py-5">
                            <i class="fas fa-exclamation-triangle fa-3x text-danger mb-3"></i>
                            <p class="text-danger">فشل تحميل البيانات</p>
                        </td>
                    </tr>
                `;
                showNotification('فشل في تحميل القواعد', 'error');
            }
        }

        // ============== WebSocket (اتصال حي) ==============
        function wsUrl() {
            const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
            return `${protocol}//${window.location.host}${routePrefix}/ws/rules`;
        }

        function connectWebSocket() {
            try {
                ws = new WebSocket(wsUrl());
            } catch {
                scheduleReconnect();
                return;
            }

            ws.onopen = () => {
                const status = document.getElementById('connectionStatus');
                status.classList.remove('status-disconnected');
                status.classList.add('status-connected');
                if (wsReconnectTimer) {
                    clearTimeout(wsReconnectTimer);
                    wsReconnectTimer = null;
                }
            };

            ws.onmessage = (e) => {
                try {
                    const data = JSON.parse(e.data || '{}');
                    if (data.type === 'rules_updated') loadRules();
                } catch {
                    loadRules();
                }
            };

            ws.onclose = () => {
                const status = document.getElementById('connectionStatus');
                status.classList.remove('status-connected');
                status.classList.add('status-disconnected');
                scheduleReconnect();
            };

            ws.onerror = () => {
                const status = document.getElementById('connectionStatus');
                status.classList.remove('status-connected');
                status.classList.add('status-disconnected');
            };
        }

        function scheduleReconnect() {
            if (wsReconnectTimer) return;
            wsReconnectTimer = setTimeout(() => {
                wsReconnectTimer = null;
                connectWebSocket();
            }, 2000);
        }

        // ============== إضافة قاعدة ==============
        addForm.addEventListener('submit', async (e) => {
            e.preventDefault();
            const formData = new FormData(addForm);
            const body = new URLSearchParams();
            body.set('keyword', formData.get('keyword') || '');
            body.set('reply', formData.get('reply') || '');
            body.set('is_active', formData.get('is_active') ? 'true' : 'false');

            submitBtn.disabled = true;
            submitBtn.innerHTML = '<i class="fas fa-spinner fa-spin"></i> جاري الحفظ...';

            try {
                const res = await fetch(routePrefix + '/admin/add', { method: 'POST', body });
                if (!res.ok) throw new Error();
                addForm.reset();
                document.getElementById('addActive').checked = true;
                await loadRules();
                showNotification('تمت الإضافة بنجاح', 'success');
            } catch {
                showNotification('فشل في الإضافة', 'error');
            } finally {
                submitBtn.disabled = false;
                submitBtn.innerHTML = '<i class="fas fa-save"></i> حفظ';
            }
        });

        // ============== أزرار التعديل/الحذف (بدون inline onclick) ==============
        rulesBody.addEventListener('click', async (e) => {
            const btn = e.target.closest('button');
            if (!btn) return;
            const id = btn.dataset.id;
            if (!id) return;

            if (btn.classList.contains('deleteBtn')) {
                if (!confirm('هل أنت متأكد من الحذف؟')) return;
                const body = new URLSearchParams();
                body.set('id', id);
                try {
                    const res = await fetch(routePrefix + '/admin/delete', { method: 'POST', body });
                    if (!res.ok) throw new Error();
                    await loadRules();
                    showNotification('تم الحذف بنجاح', 'success');
                } catch {
                    showNotification('فشل في الحذف', 'error');
                }
                return;
            }

            if (btn.classList.contains('editBtn')) {
                const rule = rulesMap.get(String(id));
                if (!rule) return;
                document.getElementById('editId').value = id;
                document.getElementById('editKeyword').value = rule.keyword || '';
                document.getElementById('editReply').value = rule.reply_text || '';
                document.getElementById('editActive').checked = normalizeBool(rule.is_active);
                editModal.show();
            }
        });

        document.getElementById('editForm').addEventListener('submit', async (e) => {
            e.preventDefault();
            const payload = {
                id: document.getElementById('editId').value,
                keyword: document.getElementById('editKeyword').value,
                reply: document.getElementById('editReply').value,
                is_active: document.getElementById('editActive').checked
            };
            try {
                const res = await fetch(routePrefix + '/admin/edit', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify(payload)
                });
                if (!res.ok) throw new Error();
                editModal.hide();
                await loadRules();
                showNotification('تم التعديل بنجاح', 'success');
            } catch {
                showNotification('فشل في التعديل', 'error');
            }
        });

        // ============== البحث ==============
        function filterRules(searchTerm) {
            if (!searchTerm) return renderRules(allRules);
            const filtered = allRules.filter(r =>
                r.keyword.toLowerCase().includes(searchTerm.toLowerCase()) ||
                r.reply_text.toLowerCase().includes(searchTerm.toLowerCase()) ||
                r.id.toString().includes(searchTerm)
            );
            renderRules(filtered);
        }

        searchInput.addEventListener('input', (e) => filterRules(e.target.value));

        // ============== تحديث يدوي ==============
        refreshBtn.addEventListener('click', loadRules);

        // ============== بدء التشغيل ==============
        loadRules();
        connectWebSocket();
