"""Developer step: the QR code for the menu's "Follow for updates" page. Needs opencv. usage: python3 menu/bake_qr.py <address>"""
import sys, cv2, numpy as np
def matrix(text):
    p = cv2.QRCodeEncoder_Params(); p.correction_level = cv2.QRCodeEncoder_CORRECT_LEVEL_M; p.mode = cv2.QRCodeEncoder_MODE_BYTE
    m = cv2.QRCodeEncoder_create(p).encode(text); ys, xs = np.where(m == 0); m = m[ys.min():ys.max() + 1, xs.min():xs.max() + 1]   # without its white edge
    assert m.shape[0] == m.shape[1] and m.shape[0] <= 32, m.shape
    big = np.pad(np.kron(m, np.ones((8, 8), np.uint8)), 32, constant_values=255); assert cv2.QRCodeDetector().detectAndDecode(big)[0] == text
    return m, big
if __name__ == "__main__":
    m, big = matrix(sys.argv[1]); n = len(m)
    print(f"enum {{ MENU_QR = {n} }};\nstatic const unsigned menu_qr[MENU_QR] = {{ " + ", ".join("0x%xu" % sum(1 << x for x in range(n) if r[x] == 0) for r in m) + " };")
    if len(sys.argv) > 2: cv2.imwrite(sys.argv[2], cv2.resize(big, None, fx=3, fy=3, interpolation=cv2.INTER_NEAREST))
