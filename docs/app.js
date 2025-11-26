async function calculateWithC(expr) {
  try {
    const res = await fetch(`http://localhost:8080/calculate?expr=${encodeURIComponent(expr)}`);
    const data = await res.json();
    return data.result;
  } catch (e) {
    return "Server Error";
  }
}
