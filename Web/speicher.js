export async function slot(value) {
  const db = await new Promise((resolve, reject) => {
    const req = indexedDB.open('aetheria', 1);
    req.onupgradeneeded = () => req.result.createObjectStore('spiel');
    req.onsuccess = () => resolve(req.result);
    req.onerror = () => reject(req.error);
  });
  try {
    return await new Promise((resolve, reject) => {
      const tx = db.transaction('spiel', value === undefined ? 'readonly' : 'readwrite');
      const store = tx.objectStore('spiel');
      const req = value === undefined ? store.get('tal') : store.put(value, 'tal');
      tx.oncomplete = () => resolve(req.result);
      tx.onabort = () => reject(tx.error);
    });
  } finally { db.close(); }
}
