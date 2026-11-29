class Shape {
    Object label() {
        return 0;
    }
}

class Square extends Shape {
    int side;

    Square(int side) {
        this.side = side;
    }

    @Override
    Object label() {
        return "square " + side;
    }
}

class Dot extends Shape {
    @Override
    Object label() {
        return 99;
    }
}

public class Prog {
    static String show(Shape s) {
        Object l = s.label();
        if (l instanceof Integer) {
            return "#" + ((Integer) l + 1);
        }
        return "name " + l;
    }

    public static void run() {
        System.out.println(show(new Shape()));
        System.out.println(show(new Square(4)));
        System.out.println(show(new Dot()));
    }
}
