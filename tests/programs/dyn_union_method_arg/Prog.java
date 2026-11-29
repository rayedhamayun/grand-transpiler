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

class Board {
    int total = 0;

    void add(int amount) {
        total = total + amount;
    }
}

public class Prog {
    public static void run() {
        Board board = new Board();
        Object v = 4;
        if (v instanceof Integer) {
            board.add((Integer) v);
        }
        v = new Point(3, 3);
        if (v instanceof Point) {
            board.add(((Point) v).sum());
        }
        System.out.println(board.total);
    }
}
