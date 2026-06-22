// app.js - small shared client-side behaviors (same as the PHP version's
// inline <script> blocks, just consolidated into one static file).

function toggleHireSection() {
    var purpose = document.getElementById('purpose').value;
    var hireSection = document.getElementById('hireSection');
    if (!hireSection) return;
    var hireFields = ['owner_name', 'owner_phone', 'hire_rate'];

    if (purpose === 'hire') {
        hireSection.style.display = 'block';
        hireFields.forEach(function (field) {
            var el = document.getElementById(field);
            if (el) el.required = true;
        });
    } else {
        hireSection.style.display = 'none';
        hireFields.forEach(function (field) {
            var el = document.getElementById(field);
            if (el) el.required = false;
        });
    }
}

document.addEventListener('DOMContentLoaded', function () {
    var alerts = document.querySelectorAll('.alert');
    alerts.forEach(function (el) {
        setTimeout(function () {
            el.classList.remove('show');
        }, 5000);
    });
});
