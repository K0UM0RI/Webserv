(function () {
  var toggle = document.getElementById('themeToggle');
  if (!toggle) return;

  toggle.addEventListener('click', function () {
    document.body.classList.toggle('light');
  });
})();
