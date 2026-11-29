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

class Registry {
    static Object last = 0;
    static int count = 0;

    static void record(Object v) {
        Registry.last = v;
        Registry.count++;
    }

    static String show() {
        Object v = Registry.last;
        if (v instanceof Integer) {
            return Registry.count + ": number " + v;
        }
        if (v instanceof String) {
            return Registry.count + ": string " + v;
        }
        return Registry.count + ": point " + ((Point) v).sum();
    }
}

public class Prog {
    public static void run() {
        System.out.println(Registry.show());
        Registry.record(5);
        System.out.println(Registry.show());
        Registry.record("five");
        System.out.println(Registry.show());
        Registry.record(new Point(2, 3));
        System.out.println(Registry.show());
    }
}
