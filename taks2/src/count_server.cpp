#include <memory>
#include <thread>
#include <chrono>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "count_action_pkg/action/count_up.hpp"

using CountUp = count_action_pkg::action::CountUp;
using GoalHandleCountUp = rclcpp_action::ServerGoalHandle<CountUp>;

class CountServer : public rclcpp::Node {
public:
  CountServer() : Node("count_server") {
    action_server_ = rclcpp_action::create_server<CountUp>(
      this, "count_up",
      std::bind(&CountServer::handle_goal, this, std::placeholders::_1, std::placeholders::_2),
      std::bind(&CountServer::handle_cancel, this, std::placeholders::_1),
      std::bind(&CountServer::handle_accepted, this, std::placeholders::_1));
  }

private:
  rclcpp_action::Server<CountUp>::SharedPtr action_server_;

  rclcpp_action::GoalResponse handle_goal(
    const rclcpp_action::GoalUUID & uuid,
    std::shared_ptr<const CountUp::Goal> goal) {
    (void)uuid;
    if (goal->target <= 0) {
      RCLCPP_WARN(this->get_logger(), "目标被拒绝：target <= 0");
      return rclcpp_action::GoalResponse::REJECT;
    }
    RCLCPP_INFO(this->get_logger(), "接受目标：%d", goal->target);
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
  }

  rclcpp_action::CancelResponse handle_cancel(
    const std::shared_ptr<GoalHandleCountUp> goal_handle) {
    (void)goal_handle;
    RCLCPP_INFO(this->get_logger(), "收到取消请求");
    return rclcpp_action::CancelResponse::ACCEPT;
  }

  void handle_accepted(const std::shared_ptr<GoalHandleCountUp> goal_handle) {
    std::thread{std::bind(&CountServer::execute, this, std::placeholders::_1), goal_handle}.detach();
  }

  void execute(const std::shared_ptr<GoalHandleCountUp> goal_handle) {
    auto goal = goal_handle->get_goal();
    auto feedback = std::make_shared<CountUp::Feedback>();
    auto result = std::make_shared<CountUp::Result>();

    for (int i = 1; i <= goal->target; ++i) {
      if (goal_handle->is_canceling()) {
        result->final_count = i - 1;
        goal_handle->canceled(result);
        RCLCPP_INFO(this->get_logger(), "已取消，实际计数：%d", result->final_count);
        return;
      }
      feedback->current_count = i;
      goal_handle->publish_feedback(feedback);
      RCLCPP_INFO(this->get_logger(), "当前计数：%d", i);
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    result->final_count = goal->target;
    goal_handle->succeed(result);
    RCLCPP_INFO(this->get_logger(), "完成，最终计数：%d", result->final_count);
  }
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<CountServer>());
  rclcpp::shutdown();
  return 0;
}