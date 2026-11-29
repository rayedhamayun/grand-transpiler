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

public class Prog {
    public static void run() {
        Object v = 0;
        int total = 0;
        for (int i = 0; i < 6; i++) {
            if (i % 3 == 0) {
                v = i;
            } else if (i % 3 == 1) {
                v = "s" + i;
            } else {
                v = new Point(i, i);
            }
            if (v instanceof Integer) {
                total = total + (Integer) v;
            } else if (v instanceof Point) {
                total = total + ((Point) v).sum();
            } else {
                System.out.println("skip " + v);
            }
        }
        System.out.println("total " + total);
    }
}
