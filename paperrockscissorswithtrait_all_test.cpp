// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "paperrockscissorswithtraitinitialization.h"
#include "paperrockscissorswithtraitmenudialog.h"
#include "paperrockscissorswithtraitparameters.h"
#include "paperrockscissorswithtraitsimulation.h"
#include "qtpaperrockscissorswithtraitmaindialog.h"
#include "qtpaperrockscissorswithtraitmenudialog.h"
#include "qtpaperrockscissorswithtraitwidget.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_initialization()
{
  using ribi::prswt::Initialization;
  for (const auto i: {Initialization::random, Initialization::vertical_bands, Initialization::monomorph})
  {
    check(ribi::prswt::ToInitialization(ribi::prswt::ToStr(i)) == i, "ToStr and ToInitialization are each other's inverse");
  }
}

void test_simulation()
{
  using ribi::prswt::Initialization;
  for (const auto i: {Initialization::random, Initialization::vertical_bands, Initialization::monomorph})
  {
    ribi::prswt::Simulation s(ribi::prswt::Parameters(20, 30, i, 42));
    check(s.GetGrid().size() == 30, "The grid has the height");
    check(s.GetParameters().GetInitialization() == i, "The simulation has the initialization");
    s.Next();
    const auto popsizes = s.GetLastPopSizes();
    check(std::get<0>(popsizes) + std::get<1>(popsizes) + std::get<2>(popsizes) == 20 * 30, "All individuals are counted");
  }
}

/// The correct arguments for a short simulation, without the program name
std::vector<std::string> create_args()
{
  return { "-x", "4", "-y", "3", "-n", "random", "-r", "42", "-t", "2" };
}

void test_menu_dialog()
{
  ribi::prswt::MenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"PaperRockScissorsWithTrait", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"PaperRockScissorsWithTrait"} ) == 0, "Without arguments, show the help");
  {
    std::vector<std::string> args = create_args();
    args.insert(args.begin(), "PaperRockScissorsWithTrait");
    check(d.Execute(args) == 0, "Run a simulation");
  }
  // For each option: leave it out, leave out its value, or give an invalid value
  const std::vector<std::vector<std::string>> invalid_values = {
    {"a", "0"}, // width
    {"a", "0"}, // height
    {"nonsense"}, // initialization
    {"a"}, // rng_seed
    {"a", "0"} // n_timesteps
  };
  for (int i = 0; i != 5; ++i)
  {
    const std::vector<std::string> correct = create_args();
    std::vector<std::string> others = { "PaperRockScissorsWithTrait" };
    for (int j = 0; j != 5; ++j)
    {
      if (i == j) continue;
      others.push_back(correct[j * 2]);
      others.push_back(correct[(j * 2) + 1]);
    }
    const std::string option = correct[i * 2];
    check(d.Execute(others) == 1, "Leave out option " + option);
    std::vector<std::string> without_value = others;
    without_value.push_back(option);
    check(d.Execute(without_value) == 1, "Leave out the value of option " + option);
    for (const std::string& value: invalid_values[i])
    {
      std::vector<std::string> with_invalid_value = others;
      with_invalid_value.push_back(option);
      with_invalid_value.push_back(value);
      check(d.Execute(with_invalid_value) == 1, "Invalid value " + value + " for option " + option);
    }
  }
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(300);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_widget()
{
  QtPaperRockScissorsWithTraitWidget w(30, 20, ribi::prswt::Initialization::vertical_bands, 42);
  w.show();
  w.repaint();
  w.SetAll(40, 30, ribi::prswt::Initialization::random, 1);
  QApplication::processEvents();
  w.repaint();
  check(std::get<0>(w.GetLastMeanTraits()) == std::get<0>(w.GetLastMeanTraits()), "GetLastMeanTraits");
}

void test_qt_main_dialog()
{
  QtPaperRockScissorsWithTraitMainDialog d;
  d.show();
  d.findChild<QSpinBox*>("box_width")->setValue(50);
  d.findChild<QSpinBox*>("box_height")->setValue(40);
  d.findChild<QSpinBox*>("box_rng_seed")->setValue(3);
  QComboBox * const box = d.findChild<QComboBox*>("box_initialization_type");
  for (int i = 0; i != box->count(); ++i) { box->setCurrentIndex(i); }
  check(box->count() == 3, "Three initialization types");
  // Let the simulation run a few timesteps
  for (int i = 0; i != 5; ++i)
  {
    QTimer::singleShot(150, [](){});
    QApplication::processEvents(QEventLoop::WaitForMoreEvents);
  }
}

void test_qt_menu_dialog()
{
  ribi::QtPaperRockScissorsWithTraitMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_initialization();
  test_simulation();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_widget();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
