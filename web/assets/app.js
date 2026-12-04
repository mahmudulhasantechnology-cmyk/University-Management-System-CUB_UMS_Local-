const $ = s => document.querySelector(s);
const page = document.body.dataset.page;

async function post(url, data) {
  const r = await fetch(url, { method: 'POST', body: new URLSearchParams(data) });
  return r.json();
}

/* ---------- LOGIN PAGE ---------- */
if (page === 'login') {
  $('#loginForm').addEventListener('submit', async e => {
    e.preventDefault();
    const user = $('#username').value.trim();
    const res = await post('/api/login', { username: user, password: $('#password').value });
    if (res.ok) {
      sessionStorage.setItem('role', res.role);
      sessionStorage.setItem('user', user);
      location.href = 'students.html';
    } else {
      $('#msg').textContent = res.error;
    }
  });
}

/* ---------- STUDENTS PAGE ---------- */
if (page === 'students') {
  const role = sessionStorage.getItem('role');
  const user = sessionStorage.getItem('user');
  if (!role) location.href = 'index.html';

  const isAdmin = role === 'admin';
  let students = [];
  let editing = false;

  $('#who').textContent = isAdmin ? 'Admin' : 'Student ' + user;
  $('#logoutBtn').onclick = () => { sessionStorage.clear(); location.href = 'index.html'; };
  if (!isAdmin) {
    $('#adminSection').style.display = 'none';
    document.querySelectorAll('.adminCol').forEach(c => c.style.display = 'none');
  }

  async function load() {
    const r = await fetch('/api/students');
    students = await r.json();
    if (!isAdmin) students = students.filter(s => String(s.id) === user);
    render();
  }

  function render() {
    const q = $('#search').value.toLowerCase();
    const tbody = $('#tbody');
    tbody.innerHTML = '';
    students
      .filter(s => (s.name + s.id + s.dept).toLowerCase().includes(q))
      .forEach(s => {
        const tr = document.createElement('tr');
        [s.id, s.name, s.dept, s.semester, s.cgpa.toFixed(2)].forEach(v => {
          const td = document.createElement('td');
          td.textContent = v;
          tr.appendChild(td);
        });
        if (isAdmin) {
          const td = document.createElement('td');
          const eb = document.createElement('button');
          eb.textContent = 'Edit';
          eb.onclick = () => startEdit(s);
          const db = document.createElement('button');
          db.textContent = 'Delete';
          db.className = 'danger';
          db.style.marginLeft = '6px';
          db.onclick = () => remove(s);
          td.append(eb, db);
          tr.appendChild(td);
        }
        tbody.appendChild(tr);
      });
  }
  $('#search').addEventListener('input', render);

  function setMsg(text, ok) {
    const m = $('#formMsg');
    m.textContent = text;
    m.className = 'msg ' + (ok ? 'ok' : 'err');
  }

  function resetForm() {
    editing = false;
    $('#studentForm').reset();
    $('#f_id').readOnly = false;
    $('#formTitle').textContent = 'Add Student';
    $('#saveBtn').textContent = 'Add Student';
    $('#cancelBtn').style.display = 'none';
  }

  function startEdit(s) {
    editing = true;
    $('#f_id').value = s.id;
    $('#f_id').readOnly = true;
    $('#f_name').value = s.name;
    $('#f_dept').value = s.dept;
    $('#f_semester').value = s.semester;
    $('#f_cgpa').value = s.cgpa;
    $('#formTitle').textContent = 'Edit Student';
    $('#saveBtn').textContent = 'Save Changes';
    $('#cancelBtn').style.display = 'inline-block';
    window.scrollTo(0, 0);
  }
  $('#cancelBtn').onclick = () => { resetForm(); setMsg('', true); };

  $('#studentForm').addEventListener('submit', async e => {
    e.preventDefault();
    const data = {
      id: $('#f_id').value, name: $('#f_name').value.trim(), dept: $('#f_dept').value.trim(),
      semester: $('#f_semester').value, cgpa: $('#f_cgpa').value
    };
    const res = await post(editing ? '/api/student_update' : '/api/students', data);
    if (res.ok) {
      setMsg(editing ? 'Student updated' : 'Student added', true);
      resetForm();
      load();
    } else {
      setMsg(res.error, false);
    }
  });

  async function remove(s) {
    if (!confirm('Delete ' + s.name + '?')) return;
    const res = await post('/api/student_delete', { id: s.id });
    if (res.ok) load(); else alert(res.error);
  }

  /* ---- CGPA calculator ---- */
  function addSubjectRow() {
    const row = document.createElement('div');
    row.className = 'row';
    row.innerHTML = '<input type="number" class="mk" placeholder="Marks (0-100)" min="0" max="100">' +
                    '<input type="number" class="cr" placeholder="Credit" min="0.5" step="0.5" value="3">';
    $('#subjects').appendChild(row);
  }
  addSubjectRow(); addSubjectRow(); addSubjectRow();
  $('#addSubject').onclick = addSubjectRow;

  $('#calcBtn').onclick = async () => {
    const marks = [], credits = [];
    document.querySelectorAll('#subjects .row').forEach(r => {
      const m = r.querySelector('.mk').value, c = r.querySelector('.cr').value;
      if (m !== '' && c !== '') { marks.push(m); credits.push(c); }
    });
    if (!marks.length) { $('#cgpaResult').textContent = 'Enter at least one subject'; return; }
    const res = await post('/api/cgpa', { marks: marks.join(','), credits: credits.join(',') });
    $('#cgpaResult').textContent = res.ok ? 'CGPA: ' + res.cgpa : res.error;
  };

  load();
}