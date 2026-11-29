class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    int sum() {
        return x + y;
    }
}

class Slot {
    Object held;

    Slot(Object held) {
        this.held = held;
    }

    int weight() {
        Object v = held;
        if (v instanceof Integer) {
            return (Integer) v * 10;
        }
        if (v instanceof String) {
            return ((String) v).length();
        }
        return ((Point) v).sum();
    }
}

public class Prog {
    static Object next(Object v) {
        if (v instanceof Integer) {
            int n = (Integer) v;
            return n > 2 ? (Object) "big" : n + 1;
        }
        if (v instanceof String) {
            return new Point(((String) v).length(), 1);
        }
        return ((Point) v).x;
    }

    public static void run() {
        Object v = 1;
        String trail = "";
        for (int i = 0; i < 6; i++) {
            Slot s = new Slot(v);
            trail = trail + s.weight() + " ";
            v = next(v);
        }
        System.out.println(trail);
    }
}
