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
    static Object state = 0;

    static void step() {
        if (state instanceof Integer) {
            state = (Integer) state < 2 ? (Object) ((Integer) state + 1) : "done";
        } else if (state instanceof Point) {
            ((Point) state).x = ((Point) state).x + 1;
        } else if (state.equals("done")) {
            state = new Point(1, 1);
        }
    }

    static String show() {
        if (state instanceof Integer) {
            return "count " + state;
        }
        if (state instanceof String) {
            return "word " + state;
        }
        return "point " + ((Point) state).sum();
    }

    public static void run() {
        for (int i = 0; i < 6; i++) {
            step();
            System.out.println(show());
        }
    }
}
